#include "EventBus.h"
#include "Log.h"
#include "Event.h"
#include "MethodRegistry.h"
#include "DispatchLifetime.h"
#include "EventStatistic.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
typedef HANDLE NativeThreadHandle;
#elif __linux__ || __APPLE__
#include <pthread.h>
typedef pthread_t NativeThreadHandle;
#endif

#if defined(QT_CORE_LIB)
#include <QMetaObject>
#include <QObject>
#endif

namespace QES {

namespace detail {
namespace {

struct DispatchThreadState
{
    DispatchThreadState() : epoch(0), depth(0) {}

    std::atomic<std::uint64_t> epoch; // 偶数=空闲，奇数=正在派发
    std::size_t depth;               // 仅属主线程访问，处理嵌套发布
};

std::mutex g_activityMtx;
std::condition_variable g_activityCv;
std::vector<DispatchThreadState*> g_activityStates;

DispatchThreadState* currentDispatchThreadState()
{
    // 状态在进程内保留：注册表不会在线程退出后留下悬垂指针。
    static thread_local DispatchThreadState* state = nullptr;
    if (!state) {
        state = new DispatchThreadState();
        std::lock_guard<std::mutex> lock(g_activityMtx);
        g_activityStates.push_back(state);
    }
    return state;
}

} // namespace

void enterDispatchActivity()
{
    DispatchThreadState* state = currentDispatchThreadState();
    if (state->depth++ == 0) {
        state->epoch.fetch_add(1, std::memory_order_acq_rel);
    }
}

void leaveDispatchActivity()
{
    DispatchThreadState* state = currentDispatchThreadState();
    if (--state->depth == 0) {
        state->epoch.fetch_add(1, std::memory_order_acq_rel);
        // notify_all 开销很小（没有等待者时几乎为空操作），保留以保证正确性。
        // 若要进一步优化可加 pendingWaiters 标记，但当前先保持简单。
        std::lock_guard<std::mutex> lock(g_activityMtx);
        g_activityCv.notify_all();
    }
}

void waitForDispatchQuiescence()
{
    std::vector<DispatchThreadState*> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_activityMtx);
        snapshot = g_activityStates;
    }

    // 跳过当前线程：本函数被“在派发线程内执行的 task”间接调用
    // （如在目标总线派发的 task 里 delete 对象，delete 触发
    //  Subscriber::shutdown -> closeAndWait）。此时当前线程被外层 batch 的
    //  DispatchActivityLease 标记为“派发中”(epoch 奇数)，若把自己也纳入等待，
    //  就要等当前 task 返回、Lease 析构才能翻回偶数——永远等不到，自锁。
    // 同一线程是串行执行的，调用 shutdown 时不可能有本对象的 handler 并发在跑，
    // 跳过自己不会漏等，其他线程仍照常等待。
    DispatchThreadState* self = currentDispatchThreadState();

    for (std::size_t i = 0; i < snapshot.size(); ++i) {
        DispatchThreadState* state = snapshot[i];
        if (state == self) {
            continue;
        }
        const std::uint64_t entered = state->epoch.load(std::memory_order_acquire);
        if ((entered & 1) == 0) {
            continue; // 关闭前不在派发中；之后进入者会看到 accepting=false
        }

        std::unique_lock<std::mutex> lock(g_activityMtx);
        g_activityCv.wait(lock, [state, entered]() {
            // 只等待旧纪元结束；新纪元的派发不阻塞本次关闭。
            return state->epoch.load(std::memory_order_acquire) != entered;
        });
    }
}

} // namespace detail

namespace {

// 以下类型在匿名 namespace 开头，因为 CppEventBus/QtEventBus 的成员函数
// 实现在前面就用到了 DispatchActivityLease。
typedef std::shared_ptr<detail::HandlerSlot> HandlerSlotPtr;
typedef std::shared_ptr<detail::SubscriberDispatchState> SubscriberStatePtr;

class DispatchActivityLease
{
public:
    DispatchActivityLease() { detail::enterDispatchActivity(); }
    ~DispatchActivityLease() { detail::leaveDispatchActivity(); }

private:
    DispatchActivityLease(const DispatchActivityLease&) = delete;
    DispatchActivityLease& operator=(const DispatchActivityLease&) = delete;
};

std::atomic<std::uint64_t> g_subscriberGeneration(1);

//////////////////////////////////////////////////////////////////////////
// class Thread

/**
 * @brief 框架线程基类：start() 之后线程自己就会转起来
 *
 * 线程启动后的执行顺序：
 *   1. run()   —— 子类做线程内初始化（可选），比如构造订阅者；
 *   2. execBus() —— 基类自动进入事件循环，一直驱动本线程的总线队列，
 *                  直到 quit()。
 *
 * 也就是子类不需要自己写 while/processEvents：
 *
 *   class Worker : public QES::Thread {
 *   public:
 *       void run() override { m_sub.reset(new Sub); }   // 订阅者活在本线程
 *   private:
 *       std::unique_ptr<Sub> m_sub;
 *   };
 *
 *   Worker w;
 *   w.start();          // 自动跑起来
 *   w.closeWait();      // 请求退出并等待线程结束
 *
 * @note 若子类需要完全自己控制循环，可以不覆盖 run()，改为在 run() 里
 *       直接调用 execBus()，基类的自动 execBus()
 *       会在其返回后再接管一次，不会重复执行任务。
 */
class Thread
{
public:
    Thread();
    virtual ~Thread();

    bool start();
    bool isRunning();

    /// 请求退出（配合 execBus 使用），并等待线程结束
    void closeWait();

    /// 请求退出事件循环
    void quit();

    /// 线程内初始化：默认空实现，返回后基类自动进入事件循环
    virtual void run() {}

    /// 阻塞驱动本线程的总线队列，直到 quit()
    /// @note 由线程跳板自动调用；子类想自己控制循环时也可以在 run() 里调
    void execBus();

protected:
    bool                _isRunning;
    NativeThreadHandle  _handle;
    std::atomic<bool>   _quit;
};

// 静态跳板函数
#ifdef _WIN32
static unsigned __stdcall threadEntry(void* arg)
{
    Thread* pThis = reinterpret_cast<Thread*>(arg);
    pThis->run();      // 线程内初始化
    pThis->execBus();  // 自动驱动本线程总线队列，直到 quit()
    return 0;
}
#else
static void* threadEntry(void* arg)
{
    Thread* pThis = reinterpret_cast<Thread*>(arg);
    pThis->run();
    pThis->execBus();
    return nullptr;
}
#endif

Thread::Thread()
    : _isRunning(false)
    , _quit(false)
#ifdef _WIN32
    , _handle(nullptr)
#else
    , _handle(0)
#endif
{
}

Thread::~Thread()
{
    closeWait();
}

bool Thread::start()
{
    if (_isRunning)
        return false;

    _quit.store(false);

#ifdef _WIN32
    _handle = reinterpret_cast<HANDLE>(_beginthreadex(
        nullptr,
        0,
        threadEntry,
        this,
        0,
        nullptr
        ));
    if (_handle == nullptr)
        return false;
#else
    int ret = pthread_create(&_handle, nullptr, threadEntry, this);
    if (ret != 0)
        return false;
#endif

    _isRunning = true;
    return true;
}

bool Thread::isRunning()
{
    return _isRunning;
}

void Thread::quit()
{
    _quit.store(true);
}

void Thread::execBus()
{
    // 只驱动当前线程已登记的总线，绝不在此创建：
    // threadEntry 在 run() 返回后调用本函数，此时若总线已被回收，
    // getCurrentEventBus() 会偷偷新建一条 autoDrive 总线（虚假线程），
    // 且以当前线程 id 为 key 却由新驱动线程执行，重新造成名实分离。
    EventBus* bus = EventBusManager::getInstance()->findEventBus(std::this_thread::get_id());
    if (!bus || _quit.load()) {
        return;
    }

    // 1ms 轮询：没有事件时让出 CPU，有事件时延迟可忽略
    while (!_quit.load()) {
        bus->processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void Thread::closeWait()
{
    if (!_isRunning)
        return;

    // 先请求退出，否则 run() 里的 execBus() 会一直阻塞，join 等不到头
    quit();

#ifdef _WIN32
    WaitForSingleObject(_handle, INFINITE);
    CloseHandle(_handle);
    _handle = nullptr;
#else
    pthread_join(_handle, nullptr);
#endif
    _isRunning = false;
}

//////////////////////////////////////////////////////////////////////////
// class CppEventBus

/**
 * @brief 纯 C++ 版总线
 *
 * autoDrive = true （默认）：
 *   构造时立刻启动一个驱动线程，线程内循环 exec()，
 *   使用方创建订阅者后什么都不用做，事件自动被消费。
 *
 * autoDrive = false：
 *   不启动驱动线程，由外部周期调用 processEvents()。
 *   Qt 主线程用这种方式，让界面订阅仍然在 GUI 线程执行。
 */
class CppEventBus : public EventBus, public Thread
{
public:
    explicit CppEventBus(bool autoDrive = true);
    ~CppEventBus() override;

    // EventBus interface
public:
    void post(const Task &task) override;
    int  processEvents() override;
    std::thread::id threadId() const override;

    // Thread interface
public:
    void run() override;

public:
    /// 阻塞式事件循环，直到 quit()
    void exec();
    void quit();

private:
    std::deque<Task>        m_tasks;
    std::mutex              m_taskMtx;
    std::condition_variable m_cv;
    bool                    m_quit;

    bool                    m_autoDrive;   ///< 是否自带驱动线程
    mutable std::mutex      m_ownerMtx;    ///< 保护 m_owner
    mutable std::condition_variable m_ownerCv;
    mutable std::thread::id m_owner;       ///< 自动模式下的驱动线程
    mutable bool            m_ownerReady;  ///< 驱动线程是否已就绪
};

CppEventBus::CppEventBus(bool autoDrive)
    : m_quit(false)
    , m_autoDrive(autoDrive)
    , m_ownerReady(false)
{
    if (m_autoDrive && !start()) {
        // 驱动线程起不来就退回手动模式，避免 threadId() 一直等不到驱动线程
        m_autoDrive = false;
    }
}

CppEventBus::~CppEventBus()
{
    quit();
    closeWait();
}

std::thread::id CppEventBus::threadId() const
{
    if (!m_autoDrive) {
        return m_threadId;  // 手动模式：由创建线程驱动
    }

    // 自动模式：等驱动线程报到，避免构造后立刻取到空 id
    std::unique_lock<std::mutex> lock(m_ownerMtx);
    m_ownerCv.wait(lock, [this]() { return m_ownerReady; });
    return m_owner;
}

void CppEventBus::run()
{
    {
        std::lock_guard<std::mutex> lock(m_ownerMtx);
        m_owner = std::this_thread::get_id();
        m_ownerReady = true;
    }
    m_ownerCv.notify_all();

    exec();
}

void CppEventBus::post(const Task &task)
{
    if (!task) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        m_tasks.push_back(task);
    }
    m_cv.notify_one();
}

int CppEventBus::processEvents()
{
    std::deque<Task> local;
    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        if (m_tasks.empty()) {
            return 0;
        }
        local.swap(m_tasks);
    }

    // 整个 batch 共享一个 DispatchActivityLease：内部每个 task 的小 Lease
    // 只增减 depth，不触发 epoch 更新/notify_all（因为 depth > 0）。
    DispatchActivityLease activity;
    for (std::size_t i = 0; i < local.size(); ++i) {
        local[i]();
    }
    return static_cast<int>(local.size());
}

void CppEventBus::exec()
{
    while (true) {
        std::deque<Task> local;

        {
            std::unique_lock<std::mutex> lock(m_taskMtx);
            m_cv.wait(lock, [this]() { return m_quit || !m_tasks.empty(); });
            if (m_quit && m_tasks.empty()) {
                return;
            }
            local.swap(m_tasks);
        }

        // 同样把一批 task 包在一个大 Lease 里，避免每个 task 各自触发 epoch 更新。
        DispatchActivityLease activity;
        for (std::size_t i = 0; i < local.size(); ++i) {
            local[i]();
        }
    }
}

void CppEventBus::quit()
{
    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        m_quit = true;
    }
    m_cv.notify_all();
}

#if defined(QT_CORE_LIB)

//////////////////////////////////////////////////////////////////////////
// class QtEventBus

/**
 * @brief Qt 版总线：供 GUI 主线程使用
 *
 * 主线程的订阅者必须留在 GUI 线程执行，因此不能像普通线程那样给总线
 * 另起驱动线程：post() 用 invokeMethod 把消费任务排回总线所属的 Qt 线程
 * 事件循环里执行。
 *
 * @note 必须在 Qt 线程（通常是主线程，且 QApplication 已构造）里创建。
 */
class QtEventBus : public EventBus
{
public:
    explicit QtEventBus();
    ~QtEventBus() override;

    // EventBus interface
public:
    void post(const Task &task) override;
    int  processEvents() override;
    std::thread::id threadId() const override;

private:
    QObject            m_context;   ///< 归属所属 Qt 线程的上下文对象
    std::deque<Task>   m_tasks;
    std::mutex         m_taskMtx;
    std::thread::id    m_threadId;  ///< 总线所属的 Qt 线程
};

QtEventBus::QtEventBus()
    : m_threadId(std::this_thread::get_id())
{
    QES_LOGD("create QtEventBus");
}

QtEventBus::~QtEventBus()
{
}

std::thread::id QtEventBus::threadId() const
{
    return m_threadId;
}

void QtEventBus::post(const Task &task)
{
    if (!task) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        m_tasks.push_back(task);
    }

    // 把消费任务排回所属线程的事件循环；
    // 目标线程没有事件分发器时本次唤醒无效，任务留在队列等待后续触发
    QMetaObject::invokeMethod(&m_context, [this]() { this->processEvents(); },
                              Qt::QueuedConnection);
}

int QtEventBus::processEvents()
{
    std::deque<Task> local;
    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        if (m_tasks.empty()) {
            return 0;
        }
        local.swap(m_tasks);
    }

    // 同 CppEventBus：整批共享一个 DispatchActivityLease。
    DispatchActivityLease activity;
    for (std::size_t i = 0; i < local.size(); ++i) {
        local[i]();
    }
    return static_cast<int>(local.size());
}

EventBus* createQtEventBusInternal()
{
    return new QtEventBus();
}

#endif // QT_CORE_LIB

//////////////////////////////////////////////////////////////////////////
// 派发实现

/**
 * @brief 同步请求的跨线程同步块
 *
 * 用 shared_ptr 持有：请求超时返回后，仍在目标线程队列里的任务
 * 会继续持有一份，直到任务执行完才释放，不会访问到已出栈的局部对象。
 */
struct RequestSync
{
    std::mutex              mtx;
    std::condition_variable cv;
    std::size_t             pending; ///< 尚未完成的跨线程处理器数量
    AnyType                 result;  ///< 跨线程处理器返回的第一个非空结果

    RequestSync() : pending(0) {}

    void addPending()
    {
        std::lock_guard<std::mutex> lock(mtx);
        ++pending;
    }

    void complete(const AnyType &value)
    {
        std::lock_guard<std::mutex> lock(mtx);
        if (result.isEmpty() && !value.isEmpty()) {
            result = value;
        }
        if (pending > 0) {
            --pending;
        }
        if (pending == 0) {
            cv.notify_all();
        }
    }

    bool wait(std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(mtx);
        if (pending == 0) {
            return true;
        }
        if (timeout.count() <= 0) {
            cv.wait(lock, [this]() { return pending == 0; });
            return true;
        }
        return cv.wait_for(lock, timeout, [this]() { return pending == 0; });
    }

    AnyType take()
    {
        std::lock_guard<std::mutex> lock(mtx);
        return result;
    }
};

/**
 * @brief 从 begin 到现在的微秒数
 */
double elapsedMicros(const std::chrono::steady_clock::time_point &begin)
{
    return std::chrono::duration_cast<std::chrono::duration<double, std::micro> >(
               std::chrono::steady_clock::now() - begin).count();
}

struct DispatchPlan
{
    struct Receiver
    {
        SubscriberStatePtr state;
        EventBus* target;
        std::thread::id affinity;
        std::vector<HandlerSlotPtr> handlers;
    };

    DispatchPlan()
        : handlerVersion(0)
        , subscriberVersion(0)
        , noHandlers(true)
    {
    }

    std::uint64_t handlerVersion;
    std::uint64_t subscriberVersion;
    bool noHandlers;
    std::vector<HandlerSlotPtr> staticHandlers;
    std::vector<Receiver> receivers;
};

struct DispatchPlanCacheEntry
{
    std::uint64_t handlerVersion = 0;
    std::uint64_t subscriberVersion = 0;
    std::shared_ptr<DispatchPlan> plan;
};

std::shared_ptr<DispatchPlan> buildDispatchPlan(RouteId routeId)
{
    FuncRegistry* registry = FuncRegistry::instance();
    EventBusManager* manager = EventBusManager::getInstance();

    // 任一侧拓扑在构建期间变化就重做，避免把半新半旧的匹配关系装入缓存。
    for (;;) {
        const std::uint64_t handlerBefore = registry->handlerGeneration();
        const std::uint64_t subscriberBefore = manager->subscriberGeneration();
        const std::vector<HandlerSlotPtr> handlerSnapshot = registry->handlerSlots(routeId);
        const std::vector<SubscriberStatePtr> states = manager->allSubscriberStates();

        std::shared_ptr<DispatchPlan> plan = std::make_shared<DispatchPlan>();
        plan->noHandlers = handlerSnapshot.empty();

        std::vector<HandlerSlotPtr> memberHandlers;
        for (std::size_t i = 0; i < handlerSnapshot.size(); ++i) {
            HandlerBase* handler = handlerSnapshot[i]->acquireDispatch();
            if (!handler) {
                continue;
            }
            if (handler->isMember()) {
                memberHandlers.push_back(handlerSnapshot[i]);
            } else {
                plan->staticHandlers.push_back(handlerSnapshot[i]);
            }
        }

        for (std::size_t i = 0; i < states.size(); ++i) {
            Subscriber* subscriber = states[i]->acquireDispatch();
            if (!subscriber) {
                continue;
            }

            DispatchPlan::Receiver receiver;
            receiver.state = states[i];
            receiver.target = subscriber->bus();
            receiver.affinity = subscriber->affinity();

            for (std::size_t h = 0; h < memberHandlers.size(); ++h) {
                HandlerBase* handler = memberHandlers[h]->acquireDispatch();
                if (handler && handler->accepts(subscriber)) {
                    receiver.handlers.push_back(memberHandlers[h]);
                }
            }

            if (!receiver.handlers.empty()) {
                plan->receivers.push_back(receiver);
            }
        }

        const std::uint64_t handlerAfter = registry->handlerGeneration();
        const std::uint64_t subscriberAfter = manager->subscriberGeneration();
        plan->handlerVersion = handlerAfter;
        plan->subscriberVersion = subscriberAfter;
        if (handlerBefore == handlerAfter && subscriberBefore == subscriberAfter) {
            return plan;
        }
    }
}

std::shared_ptr<DispatchPlan> dispatchPlanFor(const std::shared_ptr<EventBase>& event)
{
    RouteId routeId = event->routeId();
    if (routeId == 0) {
        // 未知动态路由只做查找，不做负缓存；晚注册后仍可命中。
        routeId = RouteRegistry::instance()->find(event->key()).id;
    }

    if (routeId == 0) {
        return std::make_shared<DispatchPlan>();
    }

    static thread_local std::unordered_map<RouteId, DispatchPlanCacheEntry> cache;
    DispatchPlanCacheEntry& entry = cache[routeId];
    const std::uint64_t handlerVersion = FuncRegistry::instance()->handlerGeneration();
    const std::uint64_t subscriberVersion = EventBusManager::getInstance()->subscriberGeneration();
    if (!entry.plan
        || entry.handlerVersion != handlerVersion
        || entry.subscriberVersion != subscriberVersion) {
        entry.plan = buildDispatchPlan(routeId);
        entry.handlerVersion = entry.plan->handlerVersion;
        entry.subscriberVersion = entry.plan->subscriberVersion;
    }
    return entry.plan;
}

/**
 * @brief 安全调用：单个处理器抛异常不影响其余订阅者，同时记入统计
 *
 * @param where 调用位置标识（static / same-thread / cross-thread），仅用于日志
 */
AnyType safeInvoke(const std::shared_ptr<EventBase> &event,
                   const HandlerSlotPtr &slot,
                   Subscriber *subscriber,
                   const char *where)
{
    // 开关关闭时跳过计时与事件名构造：这两项在 record* 之前发生，
    // 只判断 record* 内部无法省掉它们。默认开启，行为与原实现一致。
    const bool statsOn = EventStatistic::enabled();
    const std::chrono::steady_clock::time_point begin =
        statsOn ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point();
    EventStatistic* statistic = statsOn ? EventStatistic::instance() : nullptr;
    HandlerBase* handler = slot->acquireDispatch();
    if (!handler) {
        if (statsOn) {
            statistic->recordDropped(event->eventName());
        }
        return AnyType();
    }

    try {
        const AnyType value = event->invoke(handler, subscriber);
        if (statsOn) {
            statistic->recordDispatched(event->eventName(), elapsedMicros(begin));
        }
        return value;
    } catch (const std::exception &error) {
        // 抛异常的调用同样算"已派发"，另外再记一次失败
        if (statsOn) {
            statistic->recordDispatched(event->eventName(), elapsedMicros(begin));
            statistic->recordFailed(event->eventName());
        }
        QES_LOGE("handler threw in %s: event=%s what=%s",
                 where, event->eventName().c_str(), error.what());
    } catch (...) {
        if (statsOn) {
            statistic->recordDispatched(event->eventName(), elapsedMicros(begin));
            statistic->recordFailed(event->eventName());
        }
        QES_LOGE("handler threw unknown exception in %s: event=%s",
                 where, event->eventName().c_str());
    }

    return AnyType();
}

/**
 * @brief 派发核心：不依赖"调用线程的总线"，订阅者从全部线程的总线里收集
 *
 * 这是发布/订阅能跨线程工作的关键：订阅者登记在它自己线程的总线上，
 * 只查当前线程的总线会漏掉别的线程的对象。
 */
AnyType dispatchCore(const std::shared_ptr<EventBase> &event,
                     const SubscriberFilter &filter,
                     const std::shared_ptr<RequestSync> &sync)
{
    AnyType result;

    if (!event) {
        return result;
    }
    const DispatchActivityLease activity;
    const bool statsOn = EventStatistic::enabled();

    // 缓存命中时不再复制 handler、聚合 allSubscribers 或重复 S×H accepts。
    const std::shared_ptr<DispatchPlan> plan = dispatchPlanFor(event);

    if(!plan) return result;

    if (plan->noHandlers) {
        if (statsOn) {
            EventStatistic::instance()->recordDropped(event->eventName());
        }
        return result;
    }

    // ① 静态 / 全局处理器：没有对象归属，就在调用线程直接执行一次。
    for (std::size_t i = 0; i < plan->staticHandlers.size(); ++i) {
        AnyType value = safeInvoke(event, plan->staticHandlers[i], 0, "static");
        if (result.isEmpty() && !value.isEmpty()) {
            result = value;
        }
    }

    // ② 实例处理器：计划只缓存类型匹配；过滤器和生命周期每次派发复核。
    const std::thread::id self = std::this_thread::get_id();
    for (std::size_t r = 0; r < plan->receivers.size(); ++r) {
        const DispatchPlan::Receiver& receiver = plan->receivers[r];
        // acquireDispatch() 内部已检查 accepting，无需单独调 isAccepting()。
        Subscriber* subscriber = receiver.state->acquireDispatch();
        if (!subscriber) {
            continue;
        }

        if (receiver.affinity == self) {
            if (filter && !filter(subscriber)) {
                continue;
            }

            // 同线程：就地调用，绝不等待（request 不自锁的关键）。
            for (std::size_t h = 0; h < receiver.handlers.size(); ++h) {
                AnyType value = safeInvoke(event, receiver.handlers[h],
                                           subscriber, "same-thread");
                if (result.isEmpty() && !value.isEmpty()) {
                    result = value;
                }
            }
            continue;
        }

        // 跨线程路径：直接复用循环开头已校验过的 subscriber，无需重复 acquireDispatch。
        if (filter && !filter(subscriber)) {
            continue;
        }

        EventBus* target = receiver.target;
        if (!target) {
            if (statsOn) {
                EventStatistic::instance()->recordDropped(event->eventName());
            }
            QES_LOGW("subscriber has no bus, event dropped: %s",
                     event->eventName().c_str());
            continue;
        }

        for (std::size_t h = 0; h < receiver.handlers.size(); ++h) {
            const HandlerSlotPtr handler = receiver.handlers[h];
            if (sync) {
                sync->addPending();
            }

            const SubscriberStatePtr state = receiver.state;
            target->post([state, handler, event, sync]() {
                const DispatchActivityLease activity;
                // 排队期间可能 shutdown：出队后复核 accepting，执行期由 epoch 保护。
                Subscriber* subscriber = state->acquireDispatch();
                if (!subscriber) {
                    if (EventStatistic::enabled()) {
                        EventStatistic::instance()->recordDropped(event->eventName());
                    }
                    if (sync) {
                        sync->complete(AnyType());
                    }
                    return;
                }

                AnyType value = safeInvoke(event, handler, subscriber, "cross-thread");
                if (sync) {
                    sync->complete(value);
                }
            });
        }
    }

    return result;
}

/**
 * @brief 直接派发核心：忽略订阅者归属线程，全部在当前线程就地执行
 * @note 逃生舱语义——责任在调用方，不 post、不等待。
 */
AnyType dispatchDirectCore(const std::shared_ptr<EventBase> &event,
                           const SubscriberFilter &filter)
{
    AnyType result;
    if (!event) {
        return result;
    }
    const DispatchActivityLease activity;
    const bool statsOn = EventStatistic::enabled();

    const std::shared_ptr<DispatchPlan> plan = dispatchPlanFor(event);
    if (plan->noHandlers) {
        if (statsOn) {
            EventStatistic::instance()->recordDropped(event->eventName());
        }
        return result;
    }

    // 静态处理器：就地执行一次
    for (std::size_t i = 0; i < plan->staticHandlers.size(); ++i) {
        AnyType value = safeInvoke(event, plan->staticHandlers[i], 0, "direct-static");
        if (result.isEmpty() && !value.isEmpty()) {
            result = value;
        }
    }

    // 实例处理器：不看 affinity、不 post，全部就地调用
    for (std::size_t r = 0; r < plan->receivers.size(); ++r) {
        const DispatchPlan::Receiver& receiver = plan->receivers[r];
        Subscriber* subscriber = receiver.state->acquireDispatch();
        if (!subscriber) {
            continue;
        }
        if (filter && !filter(subscriber)) {
            continue;
        }
        for (std::size_t h = 0; h < receiver.handlers.size(); ++h) {
            AnyType value = safeInvoke(event, receiver.handlers[h],
                                       subscriber, "direct");
            if (result.isEmpty() && !value.isEmpty()) {
                result = value;
            }
        }
    }
    return result;
}

} // namespace

// ======================================================
// 后端工厂
//   useQt = true ：Qt 后端，靠 QTimer / 事件循环在 GUI 线程消费任务
//   useQt = false：纯 C++ 后端，自带驱动线程，使用方不用管线程
// ======================================================
EventBus* createEventBus(bool useQt)
{
    if (useQt) {
#if defined(QT_CORE_LIB)
        return createQtEventBusInternal();
#else
        // 未启用 Qt 后端时回退到纯 C++ 后端
        return new CppEventBus(true);
#endif
    }
    return new CppEventBus(true);
}

EventBus::EventBus()
    : m_threadId(std::this_thread::get_id())
{

}

std::thread::id EventBus::threadId() const
{
    return m_threadId;
}

void EventBus::addSubObject(Subscriber *subScriber)
{
    if (!subScriber) {
        return;
    }

    QES_LOGD("add subscriber %p on thread %llu", subScriber,
             static_cast<unsigned long long>(std::hash<std::thread::id>()(std::this_thread::get_id())));

    {
        std::lock_guard<std::mutex> lock(m_mtx);
        m_subList.push_back(subScriber->dispatchState());
    }
    g_subscriberGeneration.fetch_add(1, std::memory_order_release);
}

void EventBus::removeSubObject(Subscriber *subScriber)
{
    bool removed = false;
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        for (std::list<SubscriberStatePtr>::iterator iter = m_subList.begin();
             iter != m_subList.end();) {
            if ((*iter)->identity() == subScriber) {
                iter = m_subList.erase(iter);
                removed = true;
            } else {
                ++iter;
            }
        }
    }
    if (removed) {
        g_subscriberGeneration.fetch_add(1, std::memory_order_release);
    }
}

bool EventBus::containsSubObject(Subscriber *subScriber) const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::list<SubscriberStatePtr>::const_iterator iter = m_subList.begin();
         iter != m_subList.end(); ++iter) {
        if ((*iter)->identity() == subScriber) {
            return true;
        }
    }
    return false;
}

std::vector<Subscriber *> EventBus::subscribers() const
{
    const std::vector<SubscriberStatePtr> states = dispatchStates();
    std::vector<Subscriber*> result;
    result.reserve(states.size());
    for (std::size_t i = 0; i < states.size(); ++i) {
        detail::SubscriberDispatchState::Lease subscriber = states[i]->acquire();
        if (subscriber) {
            result.push_back(subscriber.get());
        }
    }
    return result;
}

std::vector<SubscriberStatePtr> EventBus::dispatchStates() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return std::vector<SubscriberStatePtr>(m_subList.begin(), m_subList.end());
}

std::list< Subscriber *> EventBus::find(const std::string &name)
{
    std::list<Subscriber*> result;
    const std::vector<SubscriberStatePtr> states = dispatchStates();
    for (std::size_t i = 0; i < states.size(); ++i) {
        detail::SubscriberDispatchState::Lease subscriber = states[i]->acquire();
        if (subscriber && name == subscriber->className()) {
            result.push_back(subscriber.get());
        }
    }
    return result;
}
EventBusManager EventBusManager:: s_instance;
//////////////////////////////////////////////////////////////////////////
// class EventBusManager
EventBusManager* EventBusManager::getInstance()
{
    // 进程级基础设施，刻意泄漏（leaky singleton）：退出时不析构管理器与总线。
    // 若使用函数内静态对象，退出时 _buses 的 unique_ptr 会销毁全部总线，
    // 而晚于管理器析构的 Subscriber 会在 ~Subscriber() 里通过
    // forEachEventBus 遍历已销毁的总线表（悬垂指针）而崩溃。
    // 总线与其驱动线程由操作系统在进程退出时统一回收。

    return &s_instance;
}

EventBusManager::~EventBusManager()
{
    // 进程级泄漏单例：总线由操作系统在退出时统一回收，无需清理。
}

EventBus* EventBusManager::getCurrentEventBus()
{
    return EventBusManager::getInstance()->getEventBus(std::this_thread::get_id());
}

namespace {

/// 手动驱动线程（通常是 Qt 主线程）：它的总线不自带驱动线程
std::mutex      g_manualDriveMtx;
std::thread::id g_manualDriveThread;

////////////////////////////////////////////////////////////////////////////
// 服务线程池状态：槽位数启动定，总线按槽位懒创建
////////////////////////////////////////////////////////////////////////////
/// 0=未初始化（按硬件并发数推导）；非0=配置值，initThreadPool 只写一次
std::atomic<std::size_t> g_poolSize(0);
/// 轮询游标：每个新服务取下一个槽位
std::atomic<std::size_t> g_poolCursor(0);

/// 默认槽位数：硬件并发数-1（留一核给 GUI），下限 2
std::size_t defaultPoolSize()
{
    const unsigned hw = std::thread::hardware_concurrency();
    const std::size_t safe = (hw > 1) ? static_cast<std::size_t>(hw - 1) : 1;
    return (safe < 2) ? 2 : safe;
}

} // namespace

void EventBusManager::setManualDriveThread(const std::thread::id& threadId)
{
    std::lock_guard<std::mutex> lock(g_manualDriveMtx);
    g_manualDriveThread = threadId;
}

bool EventBusManager::isManualDriveThread(const std::thread::id& threadId)
{
    std::lock_guard<std::mutex> lock(g_manualDriveMtx);
    return g_manualDriveThread == threadId;
}

EventBus* EventBusManager::mainThreadBus()
{
    std::thread::id mainId;
    {
        std::lock_guard<std::mutex> lock(g_manualDriveMtx);
        mainId = g_manualDriveThread;
    }
    if (mainId != std::thread::id()) {
        EventBus* bus = getInstance()->findEventBus(mainId);
        if (bus) {
            return bus;
        }
    }
    return getCurrentEventBus(); // 兜底：未标记主界面线程时退回当前线程
}


EventBus* EventBusManager::getEventBus(const std::thread::id& threadId)
{
    // 第一段：锁内只做一次查表，命中即返回，避免无谓加锁
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::map<std::thread::id, std::unique_ptr<EventBus> >::iterator iter = _buses.find(threadId);
        if (iter != _buses.end()) {
            return iter->second.get();
        }
    }

    // 第二段：锁外构造，EventBus 构造函数内部可能再次回调本管理器

    // 主线程（手动驱动标记）用 Qt 后端，靠 QTimer 在 GUI 线程消费任务；
    // 普通线程用纯 C++ 后端，自带驱动线程，使用方不用管线程。
    std::unique_ptr<EventBus> created(createEventBus(isManualDriveThread(threadId)));


    // 第三段：锁内二次确认后插入，处理并发创建竞争
    std::lock_guard<std::mutex> lock(_mutex);
    std::map<std::thread::id, std::unique_ptr<EventBus> >::iterator iter = _buses.find(threadId);
    if (iter != _buses.end()) {
        // 竞争失败：别的线程已抢先创建，丢弃本次构造的对象
        return iter->second.get();
    }

    EventBus* bus = created.get();
    _buses.insert(std::make_pair(threadId, std::move(created)));
    return bus;
}

EventBus* EventBusManager::findEventBus(const std::thread::id& threadId) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    std::map<std::thread::id, std::unique_ptr<EventBus> >::const_iterator iter = _buses.find(threadId);
    return (iter != _buses.end()) ? iter->second.get() : NULL;
}

bool EventBusManager::removeEventBus(const std::thread::id& threadId)
{
    std::unique_ptr<EventBus> retired;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::map<std::thread::id, std::unique_ptr<EventBus> >::iterator iter = _buses.find(threadId);
        if (iter == _buses.end()) {
            return false;
        }
        retired = std::move(iter->second);
        _buses.erase(iter);
    }
    // 锁外析构：析构链可能触发回调/回收资源，不能在持锁期间执行
    return true;
}

//////////////////////////////////////////////////////////////////////////
// 具名执行线程：框架统一创建、登记、回收

EventBusManager::NamedThread EventBusManager::acquire(const std::string& name)
{
    // 第一段：命中即复用，引用计数 +1
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::map<std::string, NamedThread>::iterator iter = _namedThreads.find(name);
        if (iter != _namedThreads.end()) {
            ++iter->second.refCount;
            return iter->second;
        }
    }

    // 第二段：锁外构造后端（构造函数内部可能回调本管理器，不能持锁）。
    // createEventBus(false) 返回自带驱动线程的 CppEventBus，
    // threadId() 会等驱动线程报到后返回其真实 id，即本总线的执行线程。
    std::unique_ptr<EventBus> created(createEventBus(false));
    std::thread::id realThreadId = created->threadId();

    // 第三段：锁内二次确认后登记，处理并发同名申请
    NamedThread record;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::map<std::string, NamedThread>::iterator iter = _namedThreads.find(name);
        if (iter != _namedThreads.end()) {
            ++iter->second.refCount;
            record = iter->second;
        } else {
            // 以真实执行线程 id 为 key 登记总线：
            // Subscriber 在该线程内构造时 getCurrentEventBus() 命中的就是它，
            // 使 affinity() == 登记项 threadId == _buses 的 key。
            EventBus* bus = 0;
            std::map<std::thread::id, std::unique_ptr<EventBus> >::iterator busIter = _buses.find(realThreadId);
            if (busIter != _buses.end()) {
                bus = busIter->second.get();
                realThreadId = bus->threadId();
            } else {
                bus = created.get();
                _buses.insert(std::make_pair(realThreadId, std::move(created)));
            }
            record.name     = name;
            record.threadId = realThreadId;
            record.bus      = bus;
            record.refCount = 1;
            _namedThreads.insert(std::make_pair(name, record));
        }
    }
    // 竞争失败或复用了已有总线时，created 在锁外析构：
    // ~CppEventBus 会 quit() + closeWait() 等待驱动线程退出，不能持锁执行。
    created.reset();
    return record;
}

bool EventBusManager::release(const std::string& name)
{
    std::thread::id victim;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::map<std::string, NamedThread>::iterator iter = _namedThreads.find(name);
        if (iter == _namedThreads.end()) {
            return false;
        }
        if (iter->second.refCount > 1) {
            --iter->second.refCount;
            return false;
        }
        victim = iter->second.threadId;
        _namedThreads.erase(iter);

        // 还有别的名字指向同一线程时不回收总线
        for (std::map<std::string, NamedThread>::const_iterator it = _namedThreads.begin();
             it != _namedThreads.end(); ++it) {
            if (it->second.threadId == victim) {
                return false;
            }
        }
    }
    // 锁外移除并析构：~CppEventBus 内部 quit() + closeWait() 会 join 驱动线程
    return removeEventBus(victim);
}

////////////////////////////////////////////////////////////////////////////
// 服务线程池
////////////////////////////////////////////////////////////////////////////
void EventBusManager::initThreadPool(std::size_t size)
{
    if (size == 0) {
        size = defaultPoolSize();
    }
    const unsigned hw = std::thread::hardware_concurrency();
    if (hw > 0 && size > static_cast<std::size_t>(hw)) {
        size = static_cast<std::size_t>(hw);
    }
    if (size < 2) {
        size = 2;
    }
    std::size_t expected = 0;
    g_poolSize.compare_exchange_strong(expected, size,
                                       std::memory_order_acq_rel);
}

std::size_t EventBusManager::threadPoolSize()
{
    const std::size_t configured = g_poolSize.load(std::memory_order_acquire);
    return configured ? configured : defaultPoolSize();
}

EventBusManager::NamedThread EventBusManager::acquireServiceThread()
{
    const std::size_t n = threadPoolSize();
    const std::size_t slot = g_poolCursor.fetch_add(1, std::memory_order_relaxed) % n;
    const std::string name = "service." + std::to_string(slot);
    return acquire(name);
}

bool EventBusManager::releaseServiceThread(const std::string& name)
{
    return release(name);
}

std::size_t EventBusManager::size() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _buses.size();
}

std::vector<std::thread::id> EventBusManager::threadIds() const
{
    std::vector<std::thread::id> result;
    std::lock_guard<std::mutex> lock(_mutex);
    result.reserve(_buses.size());
    for (std::map<std::thread::id, std::unique_ptr<EventBus> >::const_iterator iter = _buses.begin();
         iter != _buses.end(); ++iter) {
        result.push_back(iter->first);
    }
    return result;
}

std::vector<Subscriber*> EventBusManager::allSubscribers() const
{
    std::vector<EventBus*> snapshot;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        snapshot.reserve(_buses.size());
        for (std::map<std::thread::id, std::unique_ptr<EventBus> >::const_iterator iter = _buses.begin();
             iter != _buses.end(); ++iter) {
            snapshot.push_back(iter->second.get());
        }
    }

    std::vector<Subscriber*> result;
    for (std::size_t i = 0; i < snapshot.size(); ++i) {
        const std::vector<Subscriber*> one = snapshot[i]->subscribers();
        result.insert(result.end(), one.begin(), one.end());
    }
    return result;
}

std::vector<SubscriberStatePtr> EventBusManager::allSubscriberStates() const
{
    std::vector<EventBus*> snapshot;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        snapshot.reserve(_buses.size());
        for (std::map<std::thread::id, std::unique_ptr<EventBus> >::const_iterator iter = _buses.begin();
             iter != _buses.end(); ++iter) {
            snapshot.push_back(iter->second.get());
        }
    }

    std::vector<SubscriberStatePtr> result;
    for (std::size_t i = 0; i < snapshot.size(); ++i) {
        const std::vector<SubscriberStatePtr> one = snapshot[i]->dispatchStates();
        result.insert(result.end(), one.begin(), one.end());
    }
    return result;
}

std::uint64_t EventBusManager::subscriberGeneration() const
{
    return g_subscriberGeneration.load(std::memory_order_acquire);
}

AnyType EventBusManager::dispatchEvent(std::shared_ptr<EventBase> event,
                                       const SubscriberFilter &filter)
{
    if (event && EventStatistic::enabled()) {
        EventStatistic::instance()->recordPosted(event->eventName());
    }
    return dispatchCore(event, filter, std::shared_ptr<RequestSync>());
}

AnyType EventBusManager::dispatchDirect(std::shared_ptr<EventBase> event,
                                        const SubscriberFilter &filter)
{
    if (event && EventStatistic::enabled()) {
        EventStatistic::instance()->recordPosted(event->eventName());
    }
    return dispatchDirectCore(event, filter);
}

AnyType EventBusManager::requestEvent(std::shared_ptr<EventBase> event,
                                      std::chrono::milliseconds timeout,
                                      bool *completed,
                                      const SubscriberFilter &filter)
{
    if (!event) {
        if (completed) {
            *completed = true;
        }
        return AnyType();
    }

    if (EventStatistic::enabled()) {
        EventStatistic::instance()->recordPosted(event->eventName());
    }

    // 用共享所有权：请求超时返回后，队列里残留的任务仍持有它，
    // 任务晚到时只会写进这块已无人等待的状态，不会碰栈上对象
    std::shared_ptr<RequestSync> sync = std::make_shared<RequestSync>();
    AnyType local = dispatchCore(event, filter, sync);

    // 没有跨线程处理器时 pending 为 0，这里不会阻塞
    const bool done = sync->wait(timeout);
    if (completed) {
        *completed = done;
    }
    if (!done) {
        QES_LOGW("request timeout, cross-thread handlers not finished: %s",
                 event->eventName().c_str());
    }

    // 同线程结果天然同步完成，优先返回；再退回跨线程收集到的结果
    if (!local.isEmpty()) {
        return local;
    }
    return sync->take();
}

QES::EventBusManager::EventBusManager()
{
}

} // namespace QES
