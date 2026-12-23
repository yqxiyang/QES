#include "FramelessWindowHelper.h"

#include "TitleBar.h"

#include <QApplication>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#  include <windows.h>
#endif

namespace QES {
namespace frameless {

// =====================================================================
// FramelessWindowHelper
// =====================================================================

FramelessWindowHelper::FramelessWindowHelper()
    : m_installed(false)
{
}

FramelessWindowHelper* FramelessWindowHelper::instance()
{
    static FramelessWindowHelper helper;
    return &helper;
}

void FramelessWindowHelper::setDefaults(const FramelessWindowOptions& options)
{
    m_defaults = options;
}

FramelessWindowOptions FramelessWindowHelper::defaults() const
{
    return m_defaults;
}

void FramelessWindowHelper::attach(QWidget* window, TitleBar* bar,
                                   const FramelessWindowOptions& options)
{
    if (!window) {
        return;
    }
    detach(window);

    Entry entry;
    entry.window  = window;
    entry.bar     = bar;
    entry.options = options;
    m_entries.append(entry);

    if (!m_installed && qApp) {
        qApp->installNativeEventFilter(this);
        m_installed = true;
    }
}

void FramelessWindowHelper::detach(QWidget* window)
{
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).window == window) {
            m_entries.removeAt(i);
        }
    }
    if (m_entries.isEmpty() && m_installed) {
        if (qApp) {
            qApp->removeNativeEventFilter(this);
        }
        m_installed = false;
    }
}

void FramelessWindowHelper::detachAll()
{
    m_entries.clear();
    if (m_installed) {
        if (qApp) {
            qApp->removeNativeEventFilter(this);
        }
        m_installed = false;
    }
}

FramelessWindowHelper::Entry* FramelessWindowHelper::findByHwnd(void* hwnd)
{
#ifdef Q_OS_WIN
    for (int i = 0; i < m_entries.size(); ++i) {
        Entry& e = m_entries[i];
        if (e.window && reinterpret_cast<HWND>(e.window->winId()) == hwnd) {
            return &e;
        }
    }
#else
    Q_UNUSED(hwnd);
#endif
    return nullptr;
}

bool FramelessWindowHelper::nativeEventFilter(const QByteArray& eventType,
                                              void* message, long* result)
{
#ifdef Q_OS_WIN
    if (m_entries.isEmpty()
        || eventType != QByteArrayLiteral("windows_generic_MSG")) {
        return false;
    }
    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_NCCALCSIZE && msg->wParam == TRUE) {
        // 客户区占满整个窗口：DWM 不再绘制 WS_THICKFRAME 带来的原生边框（顶部浅色白边）。
        // 保留 WS_THICKFRAME，系统缩放循环与 Aero Snap 仍由 WM_NCHITTEST 的热区接管。
        Entry* e = findByHwnd(msg->hwnd);
        if (e && e->window) {
            *result = 0;
            return true;
        }
        return false;
    }
    if (msg->message != WM_NCHITTEST) {
        return false;
    }
    Entry* e = findByHwnd(msg->hwnd);
    if (!e || !e->window) {
        return false;
    }

    QWidget* w = e->window.data();
    const int x = static_cast<short>(LOWORD(msg->lParam));
    const int y = static_cast<short>(HIWORD(msg->lParam));

    // 1. 边缘热区：最大化时不允许缩放，顶部边缘优先于标题栏拖拽区
    if (e->options.resizable && !w->isMaximized()) {
        const int border = e->options.resizeBorder > 0 ? e->options.resizeBorder : 6;
        const QRect rect = w->frameGeometry();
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

    // 2. 标题栏拖拽区 → 系统接管移动 / Aero Snap / 双击最大化
    if (e->bar && e->bar->hitTestCaption(QPoint(x, y))) {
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

// =====================================================================
// 内部共享装配：把标题栏与内容区装到任意 QWidget 上
// =====================================================================

namespace detail {

/// 目标必须是顶层窗口语义；构造 TitleBar 并接管布局
TitleBar* installChrome(QWidget* window, QWidget** content, QVBoxLayout** root,
                        const FramelessWindowOptions& options)
{
    window->setWindowFlags(window->windowFlags() | Qt::FramelessWindowHint);
    // 供 QSS 识别「弹窗壳」：同主题下使用独立色区与外包边
    window->setProperty("qesFramelessPopup", true);

    TitleBar* bar = new TitleBar(window);
    bar->setTitleBarHeight(options.titleBarHeight > 0 ? options.titleBarHeight : 32);
    bar->setSystemButtonVisible(TitleBar::Minimize, options.minimizable);
    bar->setSystemButtonVisible(TitleBar::Maximize, options.maximizable);
    if (!options.title.isEmpty()) {
        bar->setTitleText(options.title);
    }

    QVBoxLayout* layout = new QVBoxLayout(window);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(bar);

    QWidget* area = new QWidget(window);
    area->setObjectName(QStringLiteral("QESFramelessContent"));
    QVBoxLayout* areaLayout = new QVBoxLayout(area);
    areaLayout->setContentsMargins(12, 12, 12, 12);
    areaLayout->setSpacing(8);
    layout->addWidget(area, 1);

    *content = area;
    *root = layout;

#ifdef Q_OS_WIN
    // FramelessWindowHint 去掉了 WS_THICKFRAME，补回以保留系统缩放循环
    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    const LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
    SetWindowLongPtr(hwnd, GWL_STYLE, style | WS_THICKFRAME);
#endif

    FramelessWindowHelper::instance()->attach(window, bar, options);
    return bar;
}

void replaceContent(QWidget* area, QWidget* content)
{
    if (!area || !content) {
        return;
    }
    QLayout* l = area->layout();
    if (!l) {
        return;
    }
    QLayoutItem* item;
    while ((item = l->takeAt(0)) != nullptr) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    l->addWidget(content);
}

} // namespace detail

} // namespace frameless
} // namespace QES
