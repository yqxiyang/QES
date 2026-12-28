#include "PersonalCenterPlugin.h"
#include "PersonalCenterListener.h"

PersonalCenterPlugin::PersonalCenterPlugin(QObject* parent)
    : QES::ui::UiExtension(parent)
{
}

QES::ui::AppWindowListener* PersonalCenterPlugin::createListener()
{
    return new PersonalCenterListener();
}
