#include "Subscriber.h"
#include "EventBus.h"
#include "DispatchLifetime.h"
#include "Log.h"

using namespace QES;

Subscriber::Subscriber()
    : m_bus(EventBusManager::getCurrentEventBus())
    , m_dispatchState(std::make_shared<detail::SubscriberDispatchState>(this))
{
    // 本线程没有总线时，管理器会顺带创建并驱动它，使用方无需操心
    m_bus->addSubObject(this);
}

Subscriber::Subscriber(EventBus* bus)
    : m_bus(bus ? bus : EventBusManager::getCurrentEventBus())
    , m_dispatchState(std::make_shared<detail::SubscriberDispatchState>(this))
{
    m_bus->addSubObject(this);
}

void Subscriber::detachFromBus()
{
    if (m_bus) {
        m_bus->removeSubObject(this);
        m_bus = 0;
    }
}

Subscriber::~Subscriber()
{
    shutdown();
    detachFromBus();

    QES_LOGD("destroy subscriber %p", static_cast<void*>(this));
}

void Subscriber::shutdown()
{
    if (m_dispatchState) {
        m_dispatchState->closeAndWait();
    }
}

bool Subscriber::isAccepting() const
{
    return m_dispatchState && m_dispatchState->isAccepting();
}

const std::shared_ptr<detail::SubscriberDispatchState>& Subscriber::dispatchState() const
{
    return m_dispatchState;
}

std::string Subscriber::className()
{

    return std::string(typeid(*this).name());
}

std::thread::id Subscriber::affinity() const
{
    if (!m_bus) {
        return std::this_thread::get_id();
    }
    // 执行线程由总线决定：自动驱动模式是驱动线程，手动模式是创建线程
    return m_bus->threadId();
}

EventBus* Subscriber::bus() const
{
    return m_bus;
}
