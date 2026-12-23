#include "ServiceModule.h"
#include "EventBus.h"

namespace QES {

ServiceModule::Slot ServiceModule::acquirePoolSlot()
{
    const EventBusManager::NamedThread nt =
        EventBusManager::getInstance()->acquireServiceThread();
    Slot slot;
    slot.bus = nt.bus;
    slot.name = nt.name;
    return slot;
}

ServiceModule::Slot ServiceModule::acquireNamedSlot(const std::string& name)
{
    const EventBusManager::NamedThread nt =
        EventBusManager::getInstance()->acquire(name);
    Slot slot;
    slot.bus = nt.bus;
    slot.name = nt.name;
    return slot;
}

ServiceModule::ServiceModule()
    : ServiceModule(acquirePoolSlot())
{
}

ServiceModule::ServiceModule(const std::string& threadName)
    : ServiceModule(acquireNamedSlot(threadName))
{
}

ServiceModule::ServiceModule(const Slot& slot)
    : Module(slot.bus)
    , m_threadName(slot.name)
{
}

ServiceModule::~ServiceModule()
{
    Subscriber::shutdown();
    Subscriber::detachFromBus(); // 先脱离，避免 release 销毁总线后 m_bus 悬垂
    if (!m_threadName.empty()) {
        EventBusManager::getInstance()->release(m_threadName);
    }
}

} // namespace QES
