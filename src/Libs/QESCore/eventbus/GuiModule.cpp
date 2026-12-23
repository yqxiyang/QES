#include "GuiModule.h"
#include "EventBus.h"

namespace QES {

GuiModule::GuiModule()
    : Module(EventBusManager::mainThreadBus())
{
}

GuiModule::~GuiModule()
{
    Subscriber::shutdown();
}

} // namespace QES
