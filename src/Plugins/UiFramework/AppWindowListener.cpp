#include "AppWindowListener.h"

namespace QES {
namespace ui {

AppWindowListener::~AppWindowListener()
{
}

void AppWindowListener::onWindowClosing(AppWindow& shell)
{
    Q_UNUSED(shell);
}

bool AppWindowListener::onWindowCloseRequested(AppWindow& shell)
{
    Q_UNUSED(shell);
    return true;
}

} // namespace ui
} // namespace QES
