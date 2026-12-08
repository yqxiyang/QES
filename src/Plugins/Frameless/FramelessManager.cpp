#include "FramelessManager.h"

#include "FramelessTitleBar.h"
#include "Shell.h"

#include <QApplication>
#include <QMenuBar>
#include <QRect>

#ifdef Q_OS_WIN
#  include <windows.h>
#endif

namespace QES {
namespace frameless {

FramelessManager::FramelessManager(QES::ui::Shell* shell)
    : QES::ui::UiManager(QStringLiteral("frameless"))
    , m_shell(shell)
    , m_titleBar(nullptr)
    , m_enabled(false)
{
    enable();
}

FramelessManager::~FramelessManager()
{
    disable();
}

bool FramelessManager::isEnabled() const
{
    return m_enabled;
}

void FramelessManager::enable()
{
    if (m_enabled || !m_shell) {
        return;
    }

    m_oldFlags = m_shell->windowFlags();

    // 标题栏融合菜单栏：菜单仍是同一个 QMenuBar 对象，MenuManager 无感知
    m_titleBar = new FramelessTitleBar(m_shell);
    m_titleBar->embedMenuBar(m_shell->menuBar());
    m_shell->setMenuWidget(m_titleBar);

    m_shell->setWindowFlags(m_oldFlags | Qt::FramelessWindowHint);

#ifdef Q_OS_WIN
    // FramelessWindowHint 会去掉 WS_THICKFRAME，补回以保留系统缩放循环
    HWND hwnd = reinterpret_cast<HWND>(m_shell->winId());
    const LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
    SetWindowLongPtr(hwnd, GWL_STYLE, style | WS_THICKFRAME);
    qApp->installNativeEventFilter(this);
#endif

    m_enabled = true;
    m_shell->show(); // setWindowFlags 会隐藏窗口，需重新显示
}

void FramelessManager::disable()
{
    if (!m_enabled || !m_shell) {
        return;
    }

#ifdef Q_OS_WIN
    qApp->removeNativeEventFilter(this);
#endif

    // 还原菜单栏与窗口装饰
    QMenuBar* bar = m_titleBar->takeMenuBar();
    m_shell->setMenuWidget(nullptr);
    if (bar) {
        m_shell->setMenuBar(bar);
    }
    m_shell->setWindowFlags(m_oldFlags);
    delete m_titleBar;
    m_titleBar = nullptr;

    m_enabled = false;
    m_shell->show();
}

void FramelessManager::removeByOwner(const QString& owner)
{
    Q_UNUSED(owner);
}

void FramelessManager::shutdown()
{
    disable();
}

bool FramelessManager::nativeEventFilter(const QByteArray& eventType,
                                         void* message,
                                         long* result)
{
#ifdef Q_OS_WIN
    if (!m_enabled || !m_shell || eventType != QByteArrayLiteral("windows_generic_MSG")) {
        return false;
    }

    MSG* msg = static_cast<MSG*>(message);
    if (msg->message != WM_NCHITTEST
        || msg->hwnd != reinterpret_cast<HWND>(m_shell->winId())) {
        return false;
    }

    // WM_NCHITTEST 的坐标在 lParam（屏幕坐标），需按有符号短整型拆解
    const int x = static_cast<short>(LOWORD(msg->lParam));
    const int y = static_cast<short>(HIWORD(msg->lParam));
    const QPoint globalPos(x, y);

    // 1. 边缘热区（最大化时不允许缩放），顶部边缘优先于标题栏拖拽区
    if (!m_shell->isMaximized()) {
        const int border = 6;
        const QRect rect = m_shell->frameGeometry();

        const bool onLeft   = x >= rect.left() && x < rect.left() + border;
        const bool onRight  = x < rect.right() && x >= rect.right() - border;
        const bool onTop    = y >= rect.top() && y < rect.top() + border;
        const bool onBottom = y < rect.bottom() && y >= rect.bottom() - border;

        int hit = 0;
        if (onTop && onLeft)           hit = HTTOPLEFT;
        else if (onTop && onRight)     hit = HTTOPRIGHT;
        else if (onBottom && onLeft)   hit = HTBOTTOMLEFT;
        else if (onBottom && onRight)  hit = HTBOTTOMRIGHT;
        else if (onLeft)               hit = HTLEFT;
        else if (onRight)              hit = HTRIGHT;
        else if (onTop)                hit = HTTOP;
        else if (onBottom)             hit = HTBOTTOM;

        if (hit != 0) {
            *result = hit;
            return true;
        }
    }

    // 2. 标题栏拖拽区 → 系统接管移动、Aero Snap、双击最大化/还原
    if (m_titleBar && m_titleBar->hitTestCaption(globalPos)) {
        *result = HTCAPTION;
        return true;
    }
#else
    Q_UNUSED(eventType);
    Q_UNUSED(message);
    Q_UNUSED(result);
#endif
    return false;
}

} // namespace frameless
} // namespace QES
