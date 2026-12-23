#include "ThemePlugin.h"
#include "ThemeListener.h"

ThemePlugin::ThemePlugin(QObject* parent)
    : QES::ui::UiExtension(parent)
{
}

QES::ui::AppWindowListener* ThemePlugin::createListener()
{
    return new ThemeListener();
}
