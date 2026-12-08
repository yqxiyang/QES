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

} // namespace ui
} // namespace QES
