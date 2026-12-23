#include "LogPlugin.h"
#include "LogListener.h"
LogPlugin::LogPlugin(QObject *parent)
    : QES::ui::UiExtension(parent)
{
}

QES::ui::AppWindowListener *LogPlugin::createListener()
{
    return new LogListener();
}

