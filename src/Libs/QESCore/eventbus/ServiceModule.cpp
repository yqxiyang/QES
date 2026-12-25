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

void ServiceModule::postTask(const Task& task)
{
    if (!isAccepting() || !task)
        return;
    // CppEventBus::post 内部加锁入队并唤醒驱动线程，可安全跨线程调用；
    // 此处不捕获 this，排队任务不会引用已析构的 ServiceModule 对象。
    if (EventBus* bus = this->bus())
        bus->post(task);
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
