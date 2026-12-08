#include "EventBus.h"
#include "Log.h"
#include "Event.h"
#include "MethodRegistry.h"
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
#include <QTimer>
#endif

namespace QES {

namespace {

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
 *       直接调用 execBus()/processBusEvents()，基类的自动 execBus()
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

    /// 非阻塞处理一次队列，返回处理数量
    int processBusEvents();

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
    EventBus* bus = EventBusManager::getCurrentEventBus();

    // 1ms 轮询：没有事件时让出 CPU，有事件时延迟可忽略
    while (!_quit.load()) {
        bus->processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

int Thread::processBusEvents()
{
    return EventBusManager::getCurrentEventBus()->processEvents();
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

    for (std::size_t i = 0; i < local.size(); ++i) {
        local[i]();
    }
    return static_cast<int>(local.size());
}

void CppEventBus::exec()
{
    while (true) {
        Task task;

        {
            std::unique_lock<std::mutex> lock(m_taskMtx);
            m_cv.wait(lock, [this]() { return m_quit || !m_tasks.empty(); });
            if (m_quit && m_tasks.empty()) {
                return;
            }
            task = m_tasks.front();
            m_tasks.pop_front();
        }

        task();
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
 * 另起驱动线程。这里用 QTimer 在总线所属的 Qt 线程里周期消费队列，
 * post() 额外用 invokeMethod 唤醒一次，缩短延迟。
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
    QTimer            *m_pump;      ///< 在所属 Qt 线程里周期驱动队列
    std::thread::id    m_threadId;  ///< 总线所属的 Qt 线程
};

QtEventBus::QtEventBus()
    : m_pump(0)
    , m_threadId(std::this_thread::get_id())
{
    // QTimer 天然属于创建它的线程：主线程的总线就在主线程消费队列，
    // 界面订阅者不会被挪到其它线程执行
//    m_pump = new QTimer(&m_context);
//    m_pump->setInterval(1);
//    QObject::connect(m_pump, &QTimer::timeout, &m_context, [this]() { this->processEvents(); });
//    m_pump->start();

    QES_LOGD("create QtEventBus");
}

QtEventBus::~QtEventBus()
{
    if (m_pump) {
        m_pump->stop();
    }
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

    // 唤醒所属线程的事件循环，任务主要在 QTimer 泵里执行；
    // 目标线程没有事件分发器时这次唤醒无效，任务会留给下一次泵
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

/**
 * @brief 安全调用：单个处理器抛异常不影响其余订阅者，同时记入统计
 *
 * @param where 调用位置标识（static / same-thread / cross-thread），仅用于日志
 */
AnyType safeInvoke(const std::shared_ptr<EventBase> &event,
                   HandlerBase *handler,
                   Subscriber *subscriber,
                   const char *where)
{
    EventStatistic* statistic = EventStatistic::instance();
    const std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();

    try {
        const AnyType value = event->invoke(handler, subscriber);
        statistic->recordDispatched(event->eventName(), elapsedMicros(begin));
        return value;
    } catch (const std::exception &error) {
        // 抛异常的调用同样算"已派发"，另外再记一次失败
        statistic->recordDispatched(event->eventName(), elapsedMicros(begin));
        statistic->recordFailed(event->eventName());
        QES_LOGE("handler threw in %s: event=%s what=%s",
                 where, event->eventName().c_str(), error.what());
    } catch (...) {
        statistic->recordDispatched(event->eventName(), elapsedMicros(begin));
        statistic->recordFailed(event->eventName());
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

    // 取该路由键下的全部处理器快照（同名不同参已被键区分开）
    const std::vector<HandlerBase*> handlers = FuncRegistry::instance()->find(event->key());
    if (handlers.empty()) {
        EventStatistic::instance()->recordDropped(event->eventName());
        QES_LOGW("no handler registered for %s", event->eventName().c_str());
        return result;
    }

    // ① 静态 / 全局处理器：没有对象归属，就在调用线程直接执行一次
    for (std::size_t i = 0; i < handlers.size(); ++i) {
        HandlerBase* handler = handlers[i];
        if (!handler || handler->isMember()) {
            continue;
        }

        AnyType value = safeInvoke(event, handler, 0, "static");
        if (result.isEmpty() && !value.isEmpty()) {
            result = value;
        }
    }

    // ② 实例处理器：先按接收者类型过滤，再按亲和性决定执行线程
    EventBusManager* manager = EventBusManager::getInstance();
    const std::thread::id self = std::this_thread::get_id();
    const std::vector<Subscriber*> subs = manager->allSubscribers();

    for (std::size_t s = 0; s < subs.size(); ++s) {
        Subscriber* sub = subs[s];

        // 定向派发：只送给过滤器认可的订阅者
        if (!sub || (filter && !filter(sub))) {
            continue;
        }

        for (std::size_t hIndex = 0; hIndex < handlers.size(); ++hIndex) {
            HandlerBase* handler = handlers[hIndex];
            if (!handler || !handler->isMember() || !handler->accepts(sub)) {
                continue;
            }

            // 同线程：就地调用，绝不等待（这是 request 不自锁的关键）
            if (sub->affinity() == self) {
                AnyType value = safeInvoke(event, handler, sub, "same-thread");
                if (result.isEmpty() && !value.isEmpty()) {
                    result = value;
                }
                continue;
            }

            // 跨线程：投递到订阅者所属的总线。
            // 总线默认自带驱动线程，投进去就有线程消费，不需要调用方操心
            EventBus* target = sub->bus();
            if (!target) {
                EventStatistic::instance()->recordDropped(event->eventName());
                QES_LOGW("subscriber has no bus, event dropped: %s",
                         event->eventName().c_str());
                continue;
            }

            if (sync) {
                sync->addPending();
            }

            target->post([target, sub, handler, event, sync]() {
                // 排队期间订阅者可能已析构，出队后复核一次
                if (!target->containsSubObject(sub)) {
                    EventStatistic::instance()->recordDropped(event->eventName());
                    if (sync) {
                        sync->complete(AnyType());
                    }
                    return;
                }

                AnyType value = safeInvoke(event, handler, sub, "cross-thread");
                if (sync) {
                    sync->complete(value);
                }
            });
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

    std::lock_guard<std::mutex> lock(m_mtx);
    m_subList.push_back(subScriber);
}

void EventBus::removeSubObject(Subscriber *subScriber)
{
    std::lock_guard<std::mutex> lock(m_mtx);
    m_subList.remove(subScriber);
}

bool EventBus::containsSubObject(Subscriber *subScriber) const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::list<Subscriber*>::const_iterator iter = m_subList.begin();
         iter != m_subList.end(); ++iter) {
        if (*iter == subScriber) {
            return true;
        }
    }
    return false;
}

std::vector<Subscriber *> EventBus::subscribers() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return std::vector<Subscriber*>(m_subList.begin(), m_subList.end());
}

std::list< Subscriber *> EventBus::find(const std::string &name)
{
    std::list<Subscriber *> result;

    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::list<Subscriber*>::const_iterator iter = m_subList.begin();
         iter != m_subList.end(); ++iter) {
        if (name == (*iter)->className()) {
            result.push_back(*iter);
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
    qDebug()<<Q_FUNC_INFO;

    clearAllEventBus();
}

EventBus* EventBusManager::getCurrentEventBus()
{
    return EventBusManager::getInstance()->getEventBus(std::this_thread::get_id());
}

namespace {

/// 手动驱动线程（通常是 Qt 主线程）：它的总线不自带驱动线程
std::mutex      g_manualDriveMtx;
std::thread::id g_manualDriveThread;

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

bool EventBusManager::hasEventBus(const std::thread::id& threadId) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _buses.find(threadId) != _buses.end();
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

void EventBusManager::clearAllEventBus()
{
//    std::map<std::thread::id, std::unique_ptr<EventBus> > retired;
    {
//        std::lock_guard<std::mutex> lock(_mutex);
//        retired.swap(_buses);
    }
    // 出锁后由 retired 批量析构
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

AnyType EventBusManager::dispatchEvent(std::shared_ptr<EventBase> event,
                                       const SubscriberFilter &filter)
{
    if (event) {
        EventStatistic::instance()->recordPosted(event->eventName());
    }
    return dispatchCore(event, filter, std::shared_ptr<RequestSync>());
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

    EventStatistic::instance()->recordPosted(event->eventName());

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

//////////////////////////////////////////////////////////////////////////
// class EventBusThreadScope

EventBusThreadScope::EventBusThreadScope()
    : _threadId(std::this_thread::get_id())
{
    EventBusManager::getInstance()->getEventBus(_threadId);
}

EventBusThreadScope::~EventBusThreadScope()
{
    EventBusManager::getInstance()->removeEventBus(_threadId);

}

QES::EventBusManager::EventBusManager() {

    qDebug()<<Q_FUNC_INFO;


}

} // namespace QES
