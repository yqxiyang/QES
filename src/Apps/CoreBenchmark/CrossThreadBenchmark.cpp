#include "CrossBenchmark.h"

#include <QESCore/MethodRegistry.h>
#include <QESCore/Module.h>
#include "EventBus.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace QESCoreBench {
namespace {

std::size_t g_crossFailures = 0;
volatile std::uint64_t g_requestResultSink = 0;

void expectCross(bool condition, const std::string& message)
{
    if (condition) {
        return;
    }
    ++g_crossFailures;
    std::cerr << "FAIL: " << message << std::endl;
}

struct CrossState
{
    CrossState() : completed(0), sink(0), expected(0) {}

    void reset(std::size_t value)
    {
        completed.store(0, std::memory_order_relaxed);
        sink.store(0, std::memory_order_relaxed);
        expected = value;
        handlerThread = std::thread::id();
    }

    void complete(std::uint64_t value)
    {
        sink.fetch_add(value, std::memory_order_relaxed);
        handlerThread = std::this_thread::get_id();
        const std::size_t done = completed.fetch_add(1, std::memory_order_acq_rel) + 1;
        if (done == expected) {
            // 与 wait 共用互斥锁，避免完成通知落在检查条件和睡眠之间。
            std::lock_guard<std::mutex> lock(waitMtx);
            completedCv.notify_all();
        }
    }

    bool wait()
    {
        std::unique_lock<std::mutex> lock(waitMtx);
        return completedCv.wait_for(lock, std::chrono::seconds(30), [this]() {
            return completed.load(std::memory_order_acquire) >= expected;
        });
    }

    std::atomic<std::size_t> completed;
    std::atomic<std::uint64_t> sink;
    std::size_t expected;
    std::thread::id handlerThread;
    std::mutex waitMtx;
    std::condition_variable completedCv;
};

class CrossSubscriber : public QES::Module
{
public:
    explicit CrossSubscriber(CrossState* state) : m_state(state) {}

    ON(crossIntNotify, onInt)
    ON(crossStringNotify, onString)
    ON(crossIntRequest, onRequest)

    void onInt(int value)
    {
        m_state->complete(static_cast<std::uint64_t>(value));
    }

    void onString(const std::string& value)
    {
        m_state->complete(value.size() + static_cast<unsigned char>(value[0]));
    }

    int onRequest(int value)
    {
        const int result = value * 2 + 1;
        m_state->complete(static_cast<std::uint64_t>(result));
        return result;
    }

private:
    CrossState* m_state;
};

class CrossPublisher : public QES::Publisher
{
public:
    PB(crossIntNotify, int)
    PB(crossStringNotify, const std::string&)
    PB(crossIntRequest, int)
};

class WorkerBusScope
{
public:
    WorkerBusScope() : m_threadId(std::this_thread::get_id())
    {
        QES::EventBusManager::getInstance()->getEventBus(m_threadId);
    }

    ~WorkerBusScope()
    {
        QES::EventBusManager::getInstance()->removeEventBus(m_threadId);
    }

private:
    std::thread::id m_threadId;
};

class CrossWorker
{
public:
    CrossWorker(std::size_t subscriberCount, CrossState* state)
        : m_subscriberCount(subscriberCount)
        , m_state(state)
        , m_ready(false)
        , m_stop(false)
    {
        m_thread = std::thread([this]() { run(); });
        try {
            waitReady();
        } catch (...) {
            {
                std::lock_guard<std::mutex> lock(m_mtx);
                m_stop = true;
            }
            m_cv.notify_all();
            if (m_thread.joinable()) {
                m_thread.join();
            }
            throw;
        }
    }

    ~CrossWorker()
    {
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_stop = true;
        }
        m_cv.notify_all();
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

    std::thread::id constructorThread() const
    {
        return m_constructorThread;
    }

private:
    void waitReady()
    {
        std::unique_lock<std::mutex> lock(m_mtx);
        if (!m_cv.wait_for(lock, std::chrono::seconds(10), [this]() { return m_ready; })) {
            throw std::runtime_error("cross worker initialization timeout");
        }
    }

    void run()
    {
        WorkerBusScope busScope;
        std::vector<std::unique_ptr<CrossSubscriber> > subscribers;
        subscribers.reserve(m_subscriberCount);
        for (std::size_t i = 0; i < m_subscriberCount; ++i) {
            subscribers.push_back(std::unique_ptr<CrossSubscriber>(new CrossSubscriber(m_state)));
        }

        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_constructorThread = std::this_thread::get_id();
            m_ready = true;
        }
        m_cv.notify_all();

        {
            std::unique_lock<std::mutex> lock(m_mtx);
            m_cv.wait(lock, [this]() { return m_stop; });
        }

        // 必须先销毁 Subscriber，再由 busScope 移除并停止总线。
        subscribers.clear();
    }

    std::size_t m_subscriberCount;
    CrossState* m_state;
    std::thread m_thread;
    std::thread::id m_constructorThread;
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_ready;
    bool m_stop;
};

struct NotifyTiming
{
    double enqueueNs;
    double endToEndNs;
};

template<typename Publish>
NotifyTiming runNotifyBatch(std::size_t iterations,
                            std::size_t subscriberCount,
                            CrossState& state,
                            Publish publish)
{
    state.reset(iterations * subscriberCount);
    const std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        publish(i);
    }
    const std::chrono::steady_clock::time_point queued = std::chrono::steady_clock::now();
    if (!state.wait()) {
        throw std::runtime_error("cross notify completion timeout");
    }

    NotifyTiming result;
    result.enqueueNs = std::chrono::duration<double, std::nano>(queued - begin).count();
    result.endToEndNs = std::chrono::duration<double, std::nano>(
        std::chrono::steady_clock::now() - begin).count();
    return result;
}

void addCrossSample(std::vector<CrossSample>& samples,
                    const std::string& scenario,
                    std::size_t subscriberCount,
                    std::size_t round,
                    const std::string& method,
                    std::size_t iterations,
                    double elapsedNs)
{
    CrossSample sample;
    sample.scenario = scenario;
    sample.subscribers = subscriberCount;
    sample.round = round;
    sample.method = method;
    sample.iterations = iterations;
    sample.batchNs = elapsedNs;
    samples.push_back(sample);
}

template<typename Publish>
void measureNotify(const std::string& scenario,
                   std::size_t subscriberCount,
                   CrossState& state,
                   Publish publish,
                   std::vector<CrossSample>& samples)
{
    const std::size_t rounds = 21;
    const std::size_t iterations = calibrateCross([&publish, &state, subscriberCount](std::size_t count) {
        runNotifyBatch(count, subscriberCount, state, publish);
    });

    runNotifyBatch(iterations, subscriberCount, state, publish);

    std::vector<double> enqueueSamples;
    std::vector<double> endToEndSamples;
    for (std::size_t round = 0; round < rounds; ++round) {
        const NotifyTiming timing = runNotifyBatch(iterations, subscriberCount, state, publish);
        const double enqueuePerEvent = timing.enqueueNs / static_cast<double>(iterations);
        const double endToEndPerEvent = timing.endToEndNs / static_cast<double>(iterations);
        enqueueSamples.push_back(enqueuePerEvent);
        endToEndSamples.push_back(endToEndPerEvent);
        addCrossSample(samples, scenario, subscriberCount, round, "enqueue",
                       iterations, timing.enqueueNs);
        addCrossSample(samples, scenario, subscriberCount, round, "end_to_end",
                       iterations, timing.endToEndNs);
    }

    printCrossSummary(scenario, subscriberCount, "enqueue", iterations,
                      summarizeCross(enqueueSamples));
    printCrossSummary(scenario, subscriberCount, "end_to_end", iterations,
                      summarizeCross(endToEndSamples));
}

void runRequestBatch(std::size_t iterations,
                     std::size_t subscriberCount,
                     CrossState& state)
{
    state.reset(iterations * subscriberCount);
    QES::EventBusManager* manager = QES::EventBusManager::getInstance();
    std::uint64_t results = 0;

    for (std::size_t i = 0; i < iterations; ++i) {
        bool completed = false;
        QES::AnyType value = manager->requestEvent(
            QES::makeEvent("crossIntRequest", static_cast<int>(i & 7)),
            std::chrono::milliseconds(5000), &completed);
        if (!completed || value.isEmpty()) {
            throw std::runtime_error("cross request timeout or empty result");
        }
        results += static_cast<std::uint64_t>(value.get<int>());
    }

    if (state.completed.load() != iterations * subscriberCount) {
        throw std::runtime_error("cross request completion count mismatch");
    }
    g_requestResultSink = g_requestResultSink + results;
}

void measureRequest(std::size_t subscriberCount,
                    CrossState& state,
                    std::vector<CrossSample>& samples)
{
    const std::size_t rounds = 21;
    const std::size_t iterations = calibrateCross([&state, subscriberCount](std::size_t count) {
        runRequestBatch(count, subscriberCount, state);
    });

    timeCrossBatch(iterations, [&state, subscriberCount](std::size_t count) {
        runRequestBatch(count, subscriberCount, state);
    });

    std::vector<double> requestSamples;
    for (std::size_t round = 0; round < rounds; ++round) {
        const double elapsed = timeCrossBatch(iterations, [&state, subscriberCount](std::size_t count) {
            runRequestBatch(count, subscriberCount, state);
        });
        requestSamples.push_back(elapsed / static_cast<double>(iterations));
        addCrossSample(samples, "cross_int_request", subscriberCount, round,
                       "request_round_trip", iterations, elapsed);
    }

    printCrossSummary("cross_int_request", subscriberCount, "request_round_trip",
                      iterations, summarizeCross(requestSamples));
}

void checkIntNotify(std::size_t subscriberCount,
                    CrossState& state,
                    const CrossWorker& worker,
                    CrossPublisher& publisher)
{
    state.reset(subscriberCount);
    publisher.post_crossIntNotify(7);
    expectCross(state.wait(), "cross int notify completion timeout");
    expectCross(state.completed.load() == subscriberCount,
                "cross int notify completion count mismatch");
    expectCross(state.sink.load() == static_cast<std::uint64_t>(subscriberCount * 7),
                "cross int notify result mismatch");
    expectCross(state.handlerThread != std::this_thread::get_id(),
                "cross handler unexpectedly ran on publisher thread");
    expectCross(state.handlerThread != worker.constructorThread(),
                "handler thread differs from CppEventBus driver expectation");
}

void runCount(std::size_t subscriberCount,
              CrossPublisher& publisher,
              std::vector<CrossSample>& samples)
{
    CrossState state;
    CrossWorker worker(subscriberCount, &state);
    checkIntNotify(subscriberCount, state, worker, publisher);

    const auto intPublish = [&publisher](std::size_t index) {
        publisher.post_crossIntNotify(static_cast<int>(index & 7));
    };
    measureNotify("cross_int_notify", subscriberCount, state, intPublish, samples);
    measureRequest(subscriberCount, state, samples);

    if (subscriberCount == 1) {
        const std::string payload(64, 'q');
        const auto stringPublish = [&publisher, &payload](std::size_t) {
            publisher.post_crossStringNotify(payload);
        };
        measureNotify("cross_string64_notify", subscriberCount, state,
                      stringPublish, samples);
    }
}

} // namespace

bool runCrossThreadBenchmarks()
{
    g_crossFailures = 0;
    std::vector<CrossSample> samples;
    bool completed = true;

    try {
        CrossPublisher publisher;
        const std::size_t counts[] = { 1, 10 };
        for (std::size_t i = 0; i < 2; ++i) {
            runCount(counts[i], publisher, samples);
        }
    } catch (const std::exception& error) {
        std::cerr << "Cross-thread benchmark exception: " << error.what() << std::endl;
        ++g_crossFailures;
        completed = false;
    }

    if (!writeCrossSamples(QStringLiteral("CoreBenchmark-cross-thread-results.csv"), samples)) {
        std::cerr << "Cannot write cross-thread benchmark samples" << std::endl;
        ++g_crossFailures;
    }

    std::cout << "cross_thread_failures=" << g_crossFailures << std::endl;
    return completed && g_crossFailures == 0;
}

} // namespace QESCoreBench
