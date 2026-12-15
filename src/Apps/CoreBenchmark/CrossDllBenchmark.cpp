#include "CrossBenchmark.h"
#include "../CoreBenchmarkPlugin/CoreBenchmarkPluginApi.h"

#include <QCoreApplication>
#include <QLibrary>
#include <QESCore/MethodRegistry.h>
#include <QESCore/Module.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace QESCoreBench {
namespace {

std::size_t g_dllFailures = 0;
volatile std::uint64_t g_dllResultSink = 0;

void expectDll(bool condition, const std::string& message)
{
    if (condition) {
        return;
    }
    ++g_dllFailures;
    std::cerr << "FAIL: " << message << std::endl;
}

struct DllState
{
    DllState() : sink(0) {}
    std::uint64_t sink;
    std::thread::id handlerThread;
};

void dllNotify(void* context, int value)
{
    DllState* state = static_cast<DllState*>(context);
    state->sink += static_cast<std::uint64_t>(value);
    state->handlerThread = std::this_thread::get_id();
}

int dllRequest(void* context, int value)
{
    DllState* state = static_cast<DllState*>(context);
    const int result = value * 2 + 1;
    state->sink += static_cast<std::uint64_t>(result);
    state->handlerThread = std::this_thread::get_id();
    return result;
}

class DllPublisher : public QES::Publisher
{
public:
    PB(dllIntNotify, int)
    PB(dllIntRequest, int)
};

class DllSession
{
public:
    typedef QES::Subscriber* (*CreateFunc)(void*, CoreBenchNotifyCallback, CoreBenchRequestCallback);
    typedef void (*DestroyFunc)(QES::Subscriber*);

    DllSession()
        : m_loader(QCoreApplication::applicationDirPath()
                   + QStringLiteral("/benchmark-plugins/CoreBenchmarkPlugin.dll"))
        , m_create(nullptr)
        , m_destroy(nullptr)
        , m_loaded(false)
        , m_closed(false)
        , m_closeOk(true)
    {
    }

    ~DllSession()
    {
        close();
    }

    bool initialize()
    {
        m_loaded = m_loader.load();
        if (!m_loaded) {
            expectDll(false, "cannot load benchmark DLL: "
                      + m_loader.errorString().toStdString());
            return false;
        }

        m_create = reinterpret_cast<CreateFunc>(m_loader.resolve("coreBenchCreateSubscriber"));
        m_destroy = reinterpret_cast<DestroyFunc>(m_loader.resolve("coreBenchDestroySubscriber"));
        if (!m_create || !m_destroy) {
            expectDll(false, "cannot resolve benchmark DLL factories");
            return false;
        }
        return true;
    }

    bool createSubscribers(std::size_t count, DllState& state)
    {
        if (!m_create || !m_destroy) {
            return false;
        }
        for (std::size_t i = 0; i < count; ++i) {
            QES::Subscriber* subscriber = m_create(&state, dllNotify, dllRequest);
            if (!subscriber) {
                expectDll(false, "benchmark DLL returned null subscriber");
                return false;
            }
            m_subscribers.push_back(subscriber);
        }
        return true;
    }

    bool close()
    {
        if (m_closed) {
            return m_closeOk;
        }
        m_closed = true;

        if (m_destroy) {
            // 先在派生对象仍完整时停止并排空，再进入 DLL 内的派生析构。
            for (std::size_t i = 0; i < m_subscribers.size(); ++i) {
                m_subscribers[i]->shutdown();
            }
            for (std::size_t i = 0; i < m_subscribers.size(); ++i) {
                m_destroy(m_subscribers[i]);
            }
        }
        m_subscribers.clear();

        if (m_loaded) {
            // 包装器中的成员函数指针指向 DLL 代码，必须先摘除再卸载。
            const std::size_t notifyHandlers =
                QES::FuncRegistry::instance()->removeAll("dllIntNotify");
            const std::size_t requestHandlers =
                QES::FuncRegistry::instance()->removeAll("dllIntRequest");
            expectDll(notifyHandlers == 1, "unexpected dll notify handler count during cleanup");
            expectDll(requestHandlers == 1, "unexpected dll request handler count during cleanup");

            if (!m_loader.unload()) {
                expectDll(false, "benchmark DLL unload failed: "
                          + m_loader.errorString().toStdString());
                m_closeOk = false;
            }
        }

        m_closeOk = m_closeOk && notifyCleanupSucceeded();
        return m_closeOk;
    }

private:
    bool notifyCleanupSucceeded() const
    {
        return !QES::FuncRegistry::instance()->findByName("dllIntNotify").size()
            && !QES::FuncRegistry::instance()->findByName("dllIntRequest").size();
    }

    QLibrary m_loader;
    CreateFunc m_create;
    DestroyFunc m_destroy;
    std::vector<QES::Subscriber*> m_subscribers;
    bool m_loaded;
    bool m_closed;
    bool m_closeOk;
};

template<typename Operation>
void measureDll(const std::string& scenario,
                const std::string& method,
                std::size_t subscriberCount,
                Operation operation,
                std::vector<CrossSample>& samples)
{
    const std::size_t rounds = 21;
    const std::size_t iterations = calibrateCross(operation);
    timeCrossBatch(iterations, operation);

    std::vector<double> values;
    values.reserve(rounds);
    for (std::size_t round = 0; round < rounds; ++round) {
        const double elapsed = timeCrossBatch(iterations, operation);
        values.push_back(elapsed / static_cast<double>(iterations));

        CrossSample sample;
        sample.scenario = scenario;
        sample.subscribers = subscriberCount;
        sample.round = round;
        sample.method = method;
        sample.iterations = iterations;
        sample.batchNs = elapsed;
        samples.push_back(sample);
    }

    printCrossSummary(scenario, subscriberCount, method, iterations,
                      summarizeCross(values));
}

void checkDllNotify(std::size_t subscriberCount,
                    DllState& state,
                    DllPublisher& publisher)
{
    state.sink = 0;
    for (std::size_t i = 0; i < subscriberCount; ++i) {
        dllNotify(&state, 7);
    }
    const std::uint64_t directResult = state.sink;

    state.sink = 0;
    publisher.post_dllIntNotify(7);
    const std::uint64_t busResult = state.sink;

    expectDll(directResult == busResult, "cross-DLL notify result mismatch");
    expectDll(state.handlerThread == std::this_thread::get_id(),
              "cross-DLL notify crossed the publisher thread");
    if (directResult != busResult || state.handlerThread != std::this_thread::get_id()) {
        throw std::runtime_error("cross-DLL notify correctness check failed");
    }
}

void checkDllRequest(std::size_t subscriberCount,
                     DllState& state,
                     DllPublisher& publisher)
{
    state.sink = 0;
    int directValue = 0;
    for (std::size_t i = 0; i < subscriberCount; ++i) {
        const int result = dllRequest(&state, 7);
        if (i == 0) {
            directValue = result;
        }
    }
    const std::uint64_t directResult = state.sink;

    state.sink = 0;
    const QES::AnyType busAny = publisher.invoke_dllIntRequest(7);
    expectDll(!busAny.isEmpty(), "cross-DLL request returned empty AnyType");
    const int busValue = busAny.get<int>();
    const std::uint64_t busResult = state.sink;

    expectDll(directResult == busResult, "cross-DLL request sink mismatch");
    expectDll(directValue == busValue, "cross-DLL request return mismatch");
    expectDll(state.handlerThread == std::this_thread::get_id(),
              "cross-DLL request crossed the publisher thread");
    if (directResult != busResult || directValue != busValue
        || state.handlerThread != std::this_thread::get_id()) {
        throw std::runtime_error("cross-DLL request correctness check failed");
    }
}

void runDllCount(std::size_t subscriberCount,
                 DllPublisher& publisher,
                 std::vector<CrossSample>& samples)
{
    DllState state;
    DllSession session;
    if (!session.initialize() || !session.createSubscribers(subscriberCount, state)) {
        session.close();
        throw std::runtime_error("cross-DLL benchmark initialization failed");
    }

    checkDllNotify(subscriberCount, state, publisher);
    checkDllRequest(subscriberCount, state, publisher);

    measureDll("cross_dll_int_notify", "eventbus_dll", subscriberCount,
               [&publisher](std::size_t iterations) {
                   for (std::size_t i = 0; i < iterations; ++i) {
                       publisher.post_dllIntNotify(static_cast<int>(i & 7));
                   }
               }, samples);

    measureDll("cross_dll_int_request", "eventbus_dll", subscriberCount,
               [&publisher](std::size_t iterations) {
                   std::uint64_t results = 0;
                   for (std::size_t i = 0; i < iterations; ++i) {
                       const QES::AnyType value = publisher.invoke_dllIntRequest(
                           static_cast<int>(i & 7));
                       if (value.isEmpty()) {
                           throw std::runtime_error("cross-DLL request failed during measurement");
                       }
                       results += static_cast<std::uint64_t>(value.get<int>());
                   }
                   g_dllResultSink = g_dllResultSink + results;
               }, samples);

    if (!session.close()) {
        throw std::runtime_error("cross-DLL cleanup failed");
    }
}

void runDllUnloadStress(DllPublisher& publisher, std::size_t rounds)
{
    for (std::size_t round = 0; round < rounds; ++round) {
        DllState state;
        DllSession session;
        if (!session.initialize() || !session.createSubscribers(1, state)) {
            session.close();
            throw std::runtime_error("cross-DLL unload stress initialization failed");
        }

        std::atomic<bool> closeDone(false);
        std::atomic<bool> closeOk(false);
        std::thread closing([&]() {
            closeOk.store(session.close(), std::memory_order_release);
            closeDone.store(true, std::memory_order_release);
        });

        std::size_t published = 0;
        while (!closeDone.load(std::memory_order_acquire)) {
            publisher.post_dllIntNotify(7);
            ++published;
        }
        closing.join();

        expectDll(closeOk.load(std::memory_order_acquire),
                  "concurrent cross-DLL close/unload failed");
        expectDll(state.sink % 7 == 0
                      && state.sink <= static_cast<std::uint64_t>(published * 7),
                  "cross-DLL unload stress produced an invalid call count");

        // 卸载后的旧线程缓存仍可能存在，但 HandlerSlot 中已没有 DLL 本体。
        publisher.post_dllIntNotify(7);
        expectDll(QES::FuncRegistry::instance()->findByName("dllIntNotify").empty()
                      && QES::FuncRegistry::instance()->findByName("dllIntRequest").empty(),
                  "DLL handlers survived concurrent unload");
    }
    std::cout << "cross_dll_unload_stress_rounds=" << rounds << std::endl;
}

} // namespace

bool runCrossDllBenchmarks()
{
    g_dllFailures = 0;
    std::vector<CrossSample> samples;
    bool completed = true;

    try {
        DllPublisher publisher;
        const std::size_t counts[] = { 1, 10 };
        for (std::size_t i = 0; i < 2; ++i) {
            runDllCount(counts[i], publisher, samples);
        }
        runDllUnloadStress(publisher, 20);
    } catch (const std::exception& error) {
        std::cerr << "Cross-DLL benchmark exception: " << error.what() << std::endl;
        ++g_dllFailures;
        completed = false;
    }

    if (!writeCrossSamples(QStringLiteral("CoreBenchmark-cross-dll-results.csv"), samples)) {
        std::cerr << "Cannot write cross-DLL benchmark samples" << std::endl;
        ++g_dllFailures;
    }

    std::cout << "cross_dll_failures=" << g_dllFailures << std::endl;
    return completed && g_dllFailures == 0;
}

} // namespace QESCoreBench
