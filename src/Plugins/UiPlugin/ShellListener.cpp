#include "ShellListener.h"

namespace QES {
namespace ui {

ShellListener::~ShellListener()
{
}

void ShellListener::onShellClosing(Shell& shell)
{
    Q_UNUSED(shell);
}

} // namespace ui
} // namespace QES
