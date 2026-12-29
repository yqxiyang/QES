#include "SettingsPlugin.h"
#include "SettingsListener.h"

SettingsPlugin::SettingsPlugin(QObject* parent)
    : QES::ui::UiExtension(parent)
{
}

QES::ui::AppWindowListener* SettingsPlugin::createListener()
{
    return new SettingsListener();
}
