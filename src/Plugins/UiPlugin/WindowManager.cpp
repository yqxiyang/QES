#include "WindowManager.h"

#include "Shell.h"

namespace QES {
namespace ui {

WindowManager::WindowManager(Shell* shell)
    : UiManager(QStringLiteral("window"))
    , m_shell(shell)
{
}

WindowManager::~WindowManager()
{
}

void WindowManager::setTitle(const QString& title)
{
    m_shell->setWindowTitle(title);
}

QString WindowManager::title() const
{
    return m_shell->windowTitle();
}

void WindowManager::setIcon(const QIcon& icon)
{
    m_shell->setWindowIcon(icon);
}

QIcon WindowManager::icon() const
{
    return m_shell->windowIcon();
}

void WindowManager::setGeometry(const QRect& geometry)
{
    m_shell->setGeometry(geometry);
}

QRect WindowManager::geometry() const
{
    return m_shell->geometry();
}

void WindowManager::setMinimumSize(const QSize& size)
{
    m_shell->setMinimumSize(size);
}

QSize WindowManager::minimumSize() const
{
    return m_shell->minimumSize();
}

void WindowManager::setMaximumSize(const QSize& size)
{
    m_shell->setMaximumSize(size);
}

QSize WindowManager::maximumSize() const
{
    return m_shell->maximumSize();
}

void WindowManager::showNormal()
{
    m_shell->showNormal();
}

void WindowManager::showMinimized()
{
    m_shell->showMinimized();
}

void WindowManager::showMaximized()
{
    m_shell->showMaximized();
}

void WindowManager::showFullScreen()
{
    m_shell->showFullScreen();
}

void WindowManager::removeByOwner(const QString& owner)
{
    Q_UNUSED(owner);
}

} // namespace ui
} // namespace QES
