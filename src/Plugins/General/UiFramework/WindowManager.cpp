#include "WindowManager.h"

#include "AppWindow.h"

namespace QES {
namespace ui {

WindowManager::WindowManager(AppWindow* shell)
    : UiManager(QStringLiteral("window"))
    , m_window(shell)
    , m_customChrome(false)
{
}

WindowManager::~WindowManager()
{
}

void WindowManager::setTitle(const QString& title)
{
    m_window->setWindowTitle(title);
}

QString WindowManager::title() const
{
    return m_window->windowTitle();
}

void WindowManager::setIcon(const QIcon& icon)
{
    m_window->setWindowIcon(icon);
}

QIcon WindowManager::icon() const
{
    return m_window->windowIcon();
}

void WindowManager::setGeometry(const QRect& geometry)
{
    m_window->setGeometry(geometry);
}

QRect WindowManager::geometry() const
{
    return m_window->geometry();
}

void WindowManager::setMinimumSize(const QSize& size)
{
    m_window->setMinimumSize(size);
}

QSize WindowManager::minimumSize() const
{
    return m_window->minimumSize();
}

void WindowManager::setMaximumSize(const QSize& size)
{
    m_window->setMaximumSize(size);
}

QSize WindowManager::maximumSize() const
{
    return m_window->maximumSize();
}

void WindowManager::showNormal()
{
    m_window->showNormal();
}

void WindowManager::showMinimized()
{
    m_window->showMinimized();
}

void WindowManager::showMaximized()
{
    m_window->showMaximized();
}

void WindowManager::showFullScreen()
{
    m_window->showFullScreen();
}

void WindowManager::setCustomChrome(bool enabled)
{
    m_customChrome = enabled;
}

bool WindowManager::hasCustomChrome() const
{
    return m_customChrome;
}

void WindowManager::removeByOwner(const QString& owner)
{
    Q_UNUSED(owner);
}

} // namespace ui
} // namespace QES
