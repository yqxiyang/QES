#include "DispatchLifetime.h"

#include <QESCore/MethodRegistry.h>
#include <QESCore/Module.h>
#include "EventBus.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace QESCoreBench {
namespace {

std::size_t g_lifetimeFailures = 0;

void expectLifetime(bool condition, const std::string& message)
{
    if (condition) {
        return;
    }
    ++g_lifetimeFailures;
    std::cerr << "FAIL: " << message << std::endl;
}

class WaitGate
{
public:
    WaitGate() : entered(false), released(false) {}

    void enterAndWait()
    {
        std::unique_lock<std::mutex> lock(mtx);
        entered = true;
        cv.notify_all();
        cv.wait(lock, [this]() { return released; });
    }

    bool waitEntered()
    {
        std::unique_lock<std::mutex> lock(mtx);
        return cv.wait_for(lock, std::chrono::seconds(10), [this]() { return entered; });
    }

    void release()
    {
        std::lock_guard<std::mutex> lock(mtx);
        released = true;
        cv.notify_all();
    }

private:
    std::mutex mtx;
    std::condition_variable cv;
    bool entered;
    bool released;
};

class TestStaticHandler
    : public QES::HandlerBase
    , public QES::ICallable<QES::AnyType, int>
{
public:
    typedef std::function<void(int)> Body;

    TestStaticHandler(const std::string& eventName,
                      const Body& body,
                      std::atomic<std::size_t>* destroyed)
        : m_eventName(eventName)
        , m_body(body)
        , m_destroyed(destroyed)
    {
    }

    ~TestStaticHandler() override
    {
        if (m_destroyed) {
            m_destroyed->fetch_add(1, std::memory_order_relaxed);
        }
    }

    bool isMember() override { return false; }
    std::string name() override { return m_eventName; }
    const char* classKey() const override { return ""; }
    bool accepts(QES::Subscriber*) const override { return true; }

    QES::AnyType invoke(QES::Subscriber*, int value) override
    {
        m_body(value);
        return QES::AnyType();
    }

private:
    std::string m_eventName;
    Body m_body;
    std::atomic<std::size_t>* m_destroyed;
};

class LifetimeSubscriber : public QES::Module
{
public:
    LifetimeSubscriber() : calls(0), sum(0) {}

    ON(lifetimePlanMember, onValue)

    void onValue(int value)
    {
        ++calls;
        sum += value;
    }

    int calls;
    int sum;
};

class NestedSubscriber : public QES::Module
{
public:
    NestedSubscriber() : outerCalls(0), innerCalls(0) {}

    ON(lifetimeNestedOuter, onOuter)
    ON(lifetimeNestedInner, onInner)

    void onOuter(int)
    {
        ++outerCalls;
        m_publisher.postEvent("lifetimeNestedInner", 1);
    }

    void onInner(int) { ++innerCalls; }

    int outerCalls;
    int innerCalls;

private:
    QES::Publisher m_publisher;
};

class BlockingSubscriber : public QES::Module
{
public:
    BlockingSubscriber(std::atomic<int>* callCount, WaitGate* gate)
        : m_calls(callCount)
        , m_gate(gate)
    {
    }

    ON(lifetimeBlockingMember, onValue)

    void onValue(int)
    {
        m_calls->fetch_add(1, std::memory_order_relaxed);
        if (m_gate) {
            m_gate->enterAndWait();
        }
    }

private:
    std::atomic<int>* m_calls;
    WaitGate* m_gate;
};

class LifetimeBusScope
{
public:
    LifetimeBusScope() : m_threadId(std::this_thread::get_id())
    {
        QES::EventBusManager::getInstance()->getEventBus(m_threadId);
    }

    ~LifetimeBusScope()
    {
        QES::EventBusManager::getInstance()->removeEventBus(m_threadId);
    }

private:
    std::thread::id m_threadId;
};

class LifetimeWorker
{
public:
    LifetimeWorker(std::atomic<int>* calls, WaitGate* gate)
        : m_calls(calls)
        , m_gate(gate)
        , m_subscriber(nullptr)
        , m_bus(nullptr)
        , m_ready(false)
        , m_stop(false)
        , m_destroyRequested(false)
        , m_destroyed(false)
    {
        m_thread = std::thread([this]() { run(); });
        std::unique_lock<std::mutex> lock(m_mtx);
        if (!m_cv.wait_for(lock, std::chrono::seconds(10), [this]() { return m_ready; })) {
            throw std::runtime_error("lifetime worker initialization timeout");
        }
    }

    ~LifetimeWorker()
    {
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_stop = true;
        }
        m_cv.notify_all();
        join();
    }

    QES::EventBus* bus() const { return m_bus; }

    void destroy()
    {
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_destroyRequested = true;
        }
        m_cv.notify_all();

        std::unique_lock<std::mutex> lock(m_mtx);
        if (!m_cv.wait_for(lock, std::chrono::seconds(30), [this]() { return m_destroyed; })) {
            throw std::runtime_error("subscriber destruction timeout");
        }
    }

    void join()
    {
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

private:
    void run()
    {
        LifetimeBusScope busScope;
        std::unique_ptr<BlockingSubscriber> subscriber(
            new BlockingSubscriber(m_calls, m_gate));
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_subscriber = subscriber.get();
            m_bus = subscriber->bus();
            m_ready = true;
        }
        m_cv.notify_all();

        {
            std::unique_lock<std::mutex> lock(m_mtx);
            m_cv.wait(lock, [this]() { return m_stop || m_destroyRequested; });
        }

        // 显式 shutdown 必须发生在派生类析构之前。
        subscriber->shutdown();
        subscriber.reset();
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_destroyed = true;
        }
        m_cv.notify_all();
    }

    std::atomic<int>* m_calls;
    WaitGate* m_gate;
    BlockingSubscriber* m_subscriber;
    QES::EventBus* m_bus;
    std::thread m_thread;
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_ready;
    bool m_stop;
    bool m_destroyRequested;
    bool m_destroyed;
};

class StressSubscriber : public QES::Module
{
public:
    explicit StressSubscriber(std::atomic<std::size_t>* calls) : m_calls(calls) {}

    ON(lifetimeStressMember, onValue)

    void onValue(int)
    {
        m_calls->fetch_add(1, std::memory_order_relaxed);
    }

private:
    std::atomic<std::size_t>* m_calls;
};

class StressWorker
{
public:
    StressWorker(std::atomic<std::size_t>* calls, std::size_t iterations)
        : m_calls(calls)
        , m_iterations(iterations)
        , m_bus(nullptr)
        , m_ready(false)
        , m_iterationsDone(false)
        , m_stop(false)
    {
        m_thread = std::thread([this]() { run(); });
        std::unique_lock<std::mutex> lock(m_mtx);
        if (!m_cv.wait_for(lock, std::chrono::seconds(10), [this]() { return m_ready; })) {
            throw std::runtime_error("stress worker initialization timeout");
        }
    }

    ~StressWorker()
    {
        stop();
        join();
    }

    bool waitIterations()
    {
        std::unique_lock<std::mutex> lock(m_mtx);
        return m_cv.wait_for(lock, std::chrono::seconds(30), [this]() {
            return m_iterationsDone;
        });
    }

    bool drain()
    {
        std::mutex drainMtx;
        std::condition_variable drainCv;
        bool drained = false;
        m_bus->post([&drainMtx, &drainCv, &drained]() {
            std::lock_guard<std::mutex> lock(drainMtx);
            drained = true;
            drainCv.notify_all();
        });
        std::unique_lock<std::mutex> lock(drainMtx);
        return drainCv.wait_for(lock, std::chrono::seconds(30), [&drained]() { return drained; });
    }

    void stop()
    {
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_stop = true;
        }
        m_cv.notify_all();
    }

    void join()
    {
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

private:
    void run()
    {
        LifetimeBusScope busScope;
        StressSubscriber stable(m_calls);
        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_bus = stable.bus();
            m_ready = true;
        }
        m_cv.notify_all();

        for (std::size_t i = 0; i < m_iterations; ++i) {
            StressSubscriber rotating(m_calls);
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            rotating.shutdown();
        }

        {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_iterationsDone = true;
        }
        m_cv.notify_all();

        {
            std::unique_lock<std::mutex> lock(m_mtx);
            m_cv.wait(lock, [this]() { return m_stop; });
        }
        stable.shutdown();
    }

    std::atomic<std::size_t>* m_calls;
    std::size_t m_iterations;
    QES::EventBus* m_bus;
    std::thread m_thread;
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_ready;
    bool m_iterationsDone;
    bool m_stop;
};

void checkPlanRebuild()
{
    QES::Publisher publisher;
    QES::FuncRegistry* registry = QES::FuncRegistry::instance();
    QES::EventBusManager* manager = QES::EventBusManager::getInstance();

    const std::uint64_t subscriberBefore = manager->subscriberGeneration();
    std::unique_ptr<LifetimeSubscriber> first(new LifetimeSubscriber());
    publisher.postEvent("lifetimePlanMember", 3);
    expectLifetime(first->calls == 1 && first->sum == 3,
                   "initial dispatch plan did not match subscriber");
    expectLifetime(manager->subscriberGeneration() > subscriberBefore,
                   "subscriber addition did not advance topology generation");

    first->shutdown();
    first.reset();
    publisher.postEvent("lifetimePlanMember", 4);
    expectLifetime(manager->subscriberGeneration() > subscriberBefore + 1,
                   "subscriber removal did not advance topology generation");

    std::unique_ptr<LifetimeSubscriber> second(new LifetimeSubscriber());
    publisher.postEvent("lifetimePlanMember", 5);
    expectLifetime(second->calls == 1 && second->sum == 5,
                   "subscriber plan was not rebuilt after removal/addition");
    second->shutdown();
    second.reset();

    std::atomic<std::size_t> destroyed(0);
    std::atomic<int> calls(0);
    TestStaticHandler* handler = new TestStaticHandler(
        "lifetimePlanStatic",
        [&calls](int value) { calls.fetch_add(value, std::memory_order_relaxed); },
        &destroyed);
    const std::uint64_t handlerBefore = registry->handlerGeneration();
    registry->add(QES::makeRouteToken<std::tuple<int> >("lifetimePlanStatic"), handler);
    publisher.postEvent("lifetimePlanStatic", 2);
    expectLifetime(calls.load() == 2, "static handler was absent from initial plan");
    expectLifetime(registry->handlerGeneration() > handlerBefore,
                   "handler addition did not advance topology generation");

    expectLifetime(registry->remove("lifetimePlanStatic", handler),
                   "cannot remove plan-rebuild static handler");
    publisher.postEvent("lifetimePlanStatic", 8);
    expectLifetime(calls.load() == 2, "removed static handler remained callable");
    expectLifetime(destroyed.load() == 1,
                   "removed static handler was not destroyed exactly once");
}

void checkNestedDispatch()
{
    QES::Publisher publisher;
    NestedSubscriber subscriber;
    publisher.postEvent("lifetimeNestedOuter", 1);
    expectLifetime(subscriber.outerCalls == 1 && subscriber.innerCalls == 1,
                   "nested dispatch did not preserve handler semantics");

    // 外层返回后 epoch 必须恢复偶数；否则这里会等待自身并超时。
    subscriber.shutdown();
    publisher.postEvent("lifetimeNestedOuter", 1);
    expectLifetime(subscriber.outerCalls == 1 && subscriber.innerCalls == 1,
                   "subscriber still received nested events after shutdown");
}

void checkHandlerDrain()
{
    QES::Publisher publisher;
    QES::FuncRegistry* registry = QES::FuncRegistry::instance();
    std::atomic<std::size_t> destroyed(0);
    std::atomic<int> calls(0);
    WaitGate gate;

    TestStaticHandler* handler = new TestStaticHandler(
        "lifetimeDrainStatic",
        [&calls, &gate](int) {
            calls.fetch_add(1, std::memory_order_relaxed);
            gate.enterAndWait();
        },
        &destroyed);
    registry->add(QES::makeRouteToken<std::tuple<int> >("lifetimeDrainStatic"), handler);

    std::thread publishing([&publisher]() {
        publisher.postEvent("lifetimeDrainStatic", 1);
    });
    expectLifetime(gate.waitEntered(), "blocking static handler was not entered");

    std::atomic<bool> removeStarted(false);
    std::atomic<bool> removeDone(false);
    std::thread removing([&]() {
        removeStarted.store(true, std::memory_order_release);
        registry->remove("lifetimeDrainStatic", handler);
        removeDone.store(true, std::memory_order_release);
    });
    while (!removeStarted.load(std::memory_order_acquire)) {
        std::this_thread::yield();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    expectLifetime(!removeDone.load(std::memory_order_acquire),
                   "unregistration did not wait for active handler");

    gate.release();
    publishing.join();
    removing.join();
    expectLifetime(removeDone.load(), "handler unregistration did not complete");
    expectLifetime(calls.load() == 1, "blocking handler call count mismatch");
    expectLifetime(destroyed.load() == 1,
                   "drained handler was not destroyed before unregistration returned");

    publisher.postEvent("lifetimeDrainStatic", 1);
    expectLifetime(calls.load() == 1, "stale plan invoked a drained handler");
}

void checkSubscriberDrainAndQueuedDrop()
{
    QES::Publisher publisher;

    std::atomic<int> activeCalls(0);
    WaitGate activeGate;
    LifetimeWorker activeWorker(&activeCalls, &activeGate);
    publisher.postEvent("lifetimeBlockingMember", 1);
    expectLifetime(activeGate.waitEntered(), "blocking member handler was not entered");

    std::atomic<bool> destroyDone(false);
    std::thread destroying([&]() {
        activeWorker.destroy();
        destroyDone.store(true, std::memory_order_release);
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    expectLifetime(!destroyDone.load(std::memory_order_acquire),
                   "subscriber shutdown did not wait for active member handler");
    activeGate.release();
    destroying.join();
    activeWorker.join();
    expectLifetime(destroyDone.load(), "active subscriber destruction did not complete");
    expectLifetime(activeCalls.load() == 1, "active member handler count mismatch");

    std::atomic<int> queuedCalls(0);
    LifetimeWorker queuedWorker(&queuedCalls, nullptr);
    WaitGate queueBlocker;
    queuedWorker.bus()->post([&queueBlocker]() { queueBlocker.enterAndWait(); });
    expectLifetime(queueBlocker.waitEntered(), "cannot block target bus for queued-drop test");

    for (int i = 0; i < 32; ++i) {
        publisher.postEvent("lifetimeBlockingMember", i);
    }
    queuedWorker.destroy();
    expectLifetime(queuedCalls.load() == 0,
                   "queued member handler ran before subscriber destruction");
    queueBlocker.release();
    queuedWorker.join();
    expectLifetime(queuedCalls.load() == 0,
                   "queued member handler ran after subscriber destruction");
}

void checkConcurrentTopologyStress()
{
    QES::Publisher publisher;
    QES::FuncRegistry* registry = QES::FuncRegistry::instance();
    const QES::RouteToken route =
        QES::makeRouteToken<std::tuple<int> >("lifetimeStressStatic");

    std::atomic<std::size_t> stableDestroyed(0);
    std::atomic<std::size_t> rotatingDestroyed(0);
    std::atomic<std::size_t> calls(0);
    TestStaticHandler* stable = new TestStaticHandler(
        "lifetimeStressStatic",
        [&calls](int) { calls.fetch_add(1, std::memory_order_relaxed); },
        &stableDestroyed);
    registry->add(route, stable);

    std::atomic<bool> stop(false);
    std::vector<std::thread> publishers;
    for (std::size_t i = 0; i < 4; ++i) {
        publishers.push_back(std::thread([&publisher, &stop]() {
            while (!stop.load(std::memory_order_acquire)) {
                publisher.postEvent("lifetimeStressStatic", 1);
            }
        }));
    }

    const std::size_t handlerIterations = 100;
    for (std::size_t i = 0; i < handlerIterations; ++i) {
        TestStaticHandler* rotating = new TestStaticHandler(
            "lifetimeStressStatic",
            [&calls](int) { calls.fetch_add(1, std::memory_order_relaxed); },
            &rotatingDestroyed);
        registry->add(route, rotating);
        std::this_thread::sleep_for(std::chrono::microseconds(100));
        expectLifetime(registry->remove("lifetimeStressStatic", rotating),
                       "concurrent rotating handler removal failed");
    }

    stop.store(true, std::memory_order_release);
    for (std::size_t i = 0; i < publishers.size(); ++i) {
        publishers[i].join();
    }
    expectLifetime(registry->remove("lifetimeStressStatic", stable),
                   "stable stress handler removal failed");
    expectLifetime(rotatingDestroyed.load() == handlerIterations,
                   "concurrent handler destruction count mismatch");
    expectLifetime(stableDestroyed.load() == 1,
                   "stable handler destruction count mismatch");
    expectLifetime(calls.load() >= handlerIterations,
                   "concurrent static stress made no progress");

    std::atomic<std::size_t> memberCalls(0);
    const std::size_t subscriberIterations = 100;
    StressWorker worker(&memberCalls, subscriberIterations);
    std::atomic<std::size_t> published(0);
    publishers.clear();
    for (std::size_t i = 0; i < 4; ++i) {
        publishers.push_back(std::thread([&publisher, &published]() {
            for (std::size_t n = 0; n < 1000; ++n) {
                publisher.postEvent("lifetimeStressMember", 1);
                published.fetch_add(1, std::memory_order_relaxed);
            }
        }));
    }

    expectLifetime(worker.waitIterations(), "subscriber stress iterations timed out");
    for (std::size_t i = 0; i < publishers.size(); ++i) {
        publishers[i].join();
    }
    expectLifetime(worker.drain(), "subscriber stress queue drain timed out");
    worker.stop();
    worker.join();

    const std::size_t expectedStable = published.load();
    const std::size_t actualCalls = memberCalls.load();
    expectLifetime(actualCalls >= expectedStable && actualCalls <= expectedStable * 2,
                   "concurrent subscriber stress call count outside valid bounds");
    std::cout << "lifetime_stress_published=" << expectedStable
              << " lifetime_stress_calls=" << actualCalls << std::endl;
}

} // namespace

bool runDispatchLifetimeChecks()
{
    g_lifetimeFailures = 0;
    try {
        checkPlanRebuild();
        checkNestedDispatch();
        checkHandlerDrain();
        checkSubscriberDrainAndQueuedDrop();
        checkConcurrentTopologyStress();
    } catch (const std::exception& error) {
        std::cerr << "Dispatch lifetime exception: " << error.what() << std::endl;
        ++g_lifetimeFailures;
    }

    std::cout << "dispatch_lifetime_failures=" << g_lifetimeFailures << std::endl;
    return g_lifetimeFailures == 0;
}

} // namespace QESCoreBench
