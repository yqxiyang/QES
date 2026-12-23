#include "FramelessManager.h"

#include "TitleBar.h"
#include "FramelessWindowHelper.h"
#include "AppWindow.h"
#include "WindowManager.h"

#include <QApplication>
#include <QMenuBar>
#include <QRect>

#ifdef Q_OS_WIN
#  include <windows.h>
#endif

namespace QES {
namespace frameless {

FramelessManager::FramelessManager(QES::ui::AppWindow* shell)
    : QES::ui::UiManager(QStringLiteral("frameless"))
    , m_window(shell)
    , m_titleBar(nullptr)
    , m_enabled(false)
{
    enable();
}

FramelessManager::~FramelessManager()
{
    disable();
    if (TitleBarProvider::instance() == this) {
        TitleBarProvider::setInstance(nullptr);
    }
}

bool FramelessManager::isEnabled() const
{
    return m_enabled;
}

void FramelessManager::enable()
{
    if (m_enabled || !m_window) {
        return;
    }

    m_oldFlags = m_window->windowFlags();

    // 标题栏融合菜单栏：菜单仍是同一个 QMenuBar 对象，MenuManager 无感知
    m_titleBar = new TitleBar(m_window);
    m_titleBar->embedMenuBar(m_window->menuBar());
    m_window->setMenuWidget(m_titleBar);

    // 告知框架装饰已由本插件接管：UiFramework 据此决定全屏展示
    if (QES::ui::WindowManager* windowManager = m_window->windowManager()) {
        windowManager->setCustomChrome(true);
    }

    m_window->setWindowFlags(m_oldFlags | Qt::FramelessWindowHint);

#ifdef Q_OS_WIN
    // FramelessWindowHint 会去掉 WS_THICKFRAME，补回以保留系统缩放循环
    HWND hwnd = reinterpret_cast<HWND>(m_window->winId());
    const LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
    SetWindowLongPtr(hwnd, GWL_STYLE, style | WS_THICKFRAME);
    // 主窗口背景 #031e30 对应的 COLORREF，供 DWM 边框色回退使用
    detail::applyFramelessDwm(m_window, 0x00301E03u);
    qApp->installNativeEventFilter(this);
#endif

    m_enabled = true;
    TitleBarProvider::setInstance(this);
}

void FramelessManager::disable()
{
    if (!m_enabled || !m_window) {
        return;
    }

#ifdef Q_OS_WIN
    qApp->removeNativeEventFilter(this);
#endif

    // 还原菜单栏与窗口装饰
    QMenuBar* bar = m_titleBar->takeMenuBar();
    m_window->setMenuWidget(nullptr);
    if (bar) {
        m_window->setMenuBar(bar);
    }
    if (QES::ui::WindowManager* windowManager = m_window->windowManager()) {
        windowManager->setCustomChrome(false);
    }
    m_window->setWindowFlags(m_oldFlags);
    delete m_titleBar;
    m_titleBar = nullptr;

    m_enabled = false;
    m_window->show();
}

void FramelessManager::setResizeBorder(int border)
{
    m_resizeBorder = border > 0 ? border : 6;
}

int FramelessManager::resizeBorder() const
{
    return m_resizeBorder;
}

TitleBar* FramelessManager::titleBar() const
{
    return m_titleBar;
}

void FramelessManager::removeByOwner(const QString& owner)
{
    if (m_titleBar) {
        m_titleBar->removeByOwner(owner);
    }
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
    if (!m_enabled || !m_window || eventType != QByteArrayLiteral("windows_generic_MSG")) {
        return false;
    }

    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_NCCALCSIZE && msg->wParam == TRUE
        && msg->hwnd == reinterpret_cast<HWND>(m_window->winId())) {
        // 客户区占满整个窗口，去掉 WS_THICKFRAME 的原生边框（顶部浅色白边）
        *result = 0;
        return true;
    }
    if (msg->message == WM_NCACTIVATE
        && msg->hwnd == reinterpret_cast<HWND>(m_window->winId())) {
        // 阻止激活/失活切换时系统重画原生白边
        *result = TRUE;
        return true;
    }
    if (msg->message != WM_NCHITTEST
        || msg->hwnd != reinterpret_cast<HWND>(m_window->winId())) {
        return false;
    }

    // WM_NCHITTEST 的坐标在 lParam（屏幕坐标），需按有符号短整型拆解
    const int x = static_cast<short>(LOWORD(msg->lParam));
    const int y = static_cast<short>(HIWORD(msg->lParam));
    const QPoint globalPos(x, y);

    // 1. 边缘热区（最大化时不允许缩放），顶部边缘优先于标题栏拖拽区
    if (!m_window->isMaximized()) {
        const int border = m_resizeBorder;
        const QRect rect = m_window->frameGeometry();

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
    if (m_titleBar && m_titleBar->hitTestCaption(globalPos) && !m_window->isFullScreen()) {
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
