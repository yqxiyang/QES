#include "Subscriber.h"
#include "EventBus.h"
#include "EventBusManager.h"
#include "Log.h"

using namespace QES;

Subscriber::Subscriber()
    : m_bus(EventBusManager::getCurrentEventBus())
{
    // 本线程没有总线时，管理器会顺带创建并驱动它，使用方无需操心
    m_bus->addSubObject(this);
}

Subscriber::~Subscriber()
{
    // 从所有线程的总线里摘除，避免总线继续持有即将失效的指针
    EventBusManager::getInstance()->forEachEventBus(
        [this](EventBus* bus) { bus->removeSubObject(this); });

    QES_LOGD("destroy subscriber %p", static_cast<void*>(this));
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
