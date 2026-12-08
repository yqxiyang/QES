#ifndef QES_FRAMELESS_MANAGER_H
#define QES_FRAMELESS_MANAGER_H

#include "UiManager.h"

#include <QAbstractNativeEventFilter>
#include <QMainWindow>
#include <QSet>

namespace QES {
namespace ui { class AppWindow; }

namespace frameless {

class FramelessTitleBar;

/**
 * @brief 无边框窗口管理器（区域 id："frameless"）
 *
 * 外部 UiManager 子类的首个实例：基于 AppWindow 的 QMainWindow 公开 API 实现，
 * 对 UiFrameworkPlugin 零修改（开闭原则实证）。
 *
 * 实现路线（Windows 原生）：
 *   - Qt::FramelessWindowHint 去系统边框，补 WS_THICKFRAME 保留缩放能力；
 *   - 注册 QAbstractNativeEventFilter 处理 AppWindow 的 WM_NCHITTEST：
 *     标题栏拖拽区 → HTCAPTION（系统接管移动/Aero Snap/双击最大化），
 *     四边四角热区 → HTLEFT…HTBOTTOMRIGHT（系统接管 8 向缩放）；
 *   - 标题栏经 QMainWindow::setMenuWidget() 安装，菜单栏融合其中。
 *
 * 卸载路径：析构/shutdown 先还原普通窗口（摘过滤器、还原菜单栏与窗口标志），
 * 保证不会在已卸载 DLL 上残留消息过滤器。
 */
class FramelessManager : public QES::ui::UiManager,
                         public QAbstractNativeEventFilter
{
public:
    explicit FramelessManager(QES::ui::AppWindow* shell);
    ~FramelessManager() Q_DECL_OVERRIDE;

    bool isEnabled() const;

    /// UiManager：自身资源由 AppWindow 统一回收，无按 owner 分散资源
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;
    void shutdown() Q_DECL_OVERRIDE;

    /// QAbstractNativeEventFilter
    bool nativeEventFilter(const QByteArray& eventType,
                           void* message,
                           long* result) Q_DECL_OVERRIDE;

private:
    void enable();
    void disable();

    QES::ui::AppWindow* m_window;
    FramelessTitleBar* m_titleBar;
    bool         m_enabled;
    Qt::WindowFlags m_oldFlags;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_MANAGER_H
