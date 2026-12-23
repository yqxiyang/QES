#include "Publisher.h"
#include "EventBus.h"
using namespace QES;
Publisher::Publisher()
{

}

AnyType Publisher::postEvent(std::shared_ptr<EventBase> base)
{
    // 走管理器的全局派发：订阅者可能登记在别的线程的总线上，
    // 只查当前线程的总线会漏掉它们
    return EventBusManager::getInstance()->dispatchEvent(base);
}

AnyType Publisher::postEvent(std::shared_ptr<EventBase> base,
                             const SubscriberFilter& filter)
{
    return EventBusManager::getInstance()->dispatchEvent(base, filter);
}

AnyType Publisher::requestEventImpl(std::shared_ptr<EventBase> base,
                                    std::chrono::milliseconds timeout,
                                    const SubscriberFilter& filter)
{
    return EventBusManager::getInstance()->requestEvent(base, timeout, 0, filter);
}

AnyType Publisher::invokeDirectImpl(std::shared_ptr<EventBase> base)
{
    return EventBusManager::getInstance()->dispatchDirect(base, SubscriberFilter());
}
