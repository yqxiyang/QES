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

void AppWindowListener::setOwnerName(const QString& owner)
{
    m_ownerName = owner;
}

QString AppWindowListener::ownerName() const
{
    return m_ownerName;
}

} // namespace ui
} // namespace QES
