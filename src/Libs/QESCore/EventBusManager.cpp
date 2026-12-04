#include "EventBusManager.h"
#include "EventBus.h"
#include "Event.h"
#include "Log.h"
#include "MethodRegistry.h"

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace QES
{

namespace {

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
        QES_LOGW("no handler registered for %s", event->eventName().c_str());
        return result;
    }

    // ① 静态 / 全局处理器：没有对象归属，就在调用线程直接执行一次
    for (std::size_t i = 0; i < handlers.size(); ++i) {
        HandlerBase* handler = handlers[i];
        if (!handler || handler->isMember()) {
            continue;
        }

        AnyType value = event->invoke(handler, 0);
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
                AnyType value = event->invoke(handler, sub);
                if (result.isEmpty() && !value.isEmpty()) {
                    result = value;
                }
                continue;
            }

            // 跨线程：投递到订阅者所属的总线。
            // 总线默认自带驱动线程，投进去就有线程消费，不需要调用方操心
            EventBus* target = sub->bus();
            if (!target) {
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
                    if (sync) {
                        sync->complete(AnyType());
                    }
                    return;
                }

                AnyType value = event->invoke(handler, sub);
                if (sync) {
                    sync->complete(value);
                }
            });
        }
    }

    return result;
}

} // namespace

EventBusManager* EventBusManager::getInstance()
{
    static EventBusManager s_instance;
    return &s_instance;
}

EventBusManager::~EventBusManager()
{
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

} // namespace QES
