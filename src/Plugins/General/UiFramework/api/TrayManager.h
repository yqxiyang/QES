#ifndef QES_UI_TRAY_MANAGER_H
#define QES_UI_TRAY_MANAGER_H

#include "ActionConsumer.h"
#include "UiManager.h"
#include <QList>
#include <QString>

#include <cstddef>

class QAction;
class QMenu;
class QSystemTrayIcon;

namespace QES {
namespace ui {

class AppWindow;

/**
 * @brief 系统托盘管理器（内置区域 id："tray"，AppWindow::tray() 访问）
 *
 * 托盘右键菜单与主界面菜单/工具条共享 ActionManager 中的同一份 QAction，
 * 因此"显示主窗口""退出"等动作的状态在各处天然同步。
 *
 * 内置默认菜单：显示主窗口 / 退出（owner 为空，不随业务插件卸载回收）。
 * 默认不显示托盘图标：业务在自己的 AppWindowListener::onWindowReady 里
 * 调 tray()->activate() 才驻留托盘；默认双击切换主窗口显隐，
 * setActivationHandler() 可接管单击/双击行为（如单击唤起、后台运行）。
 *
 * 卸载路径：shutdown()/析构时隐藏托盘并清理菜单引用，
 * 不会在插件 DLL 卸载后残留托盘图标。
 *
 * @note 全部接口仅允许 GUI 线程调用。
 */
class UIFRAME_EXPORT TrayManager : public UiManager, public ActionConsumer
{
public:
    explicit TrayManager(AppWindow* window);
    ~TrayManager() Q_DECL_OVERRIDE;

    /// 系统托盘是否可用（部分 Linux 桌面/精简环境不可用）
    static bool isAvailable();

    /// 显示托盘图标；iconPath 为空时使用主窗口图标。重复调用幂等
    bool activate(const QString& iconPath = QString(),
                  const QString& tooltip = QString());

    /// 隐藏托盘图标（保留菜单配置，可再次 activate）
    void deactivate();
    bool isActive() const;

    /// 气泡通知；托盘未激活时静默忽略
    void showMessage(const QString& title,
                     const QString& text,
                     int timeoutMs = 5000);

    /**
     * @brief 托盘激活原因（与 QSystemTrayIcon::ActivationReason 对应）
     */
    enum ActivationReason {
        ActivateUnknown    = 0,  ///< 未知
        ActivateContext    = 1,  ///< 请求上下文菜单
        ActivateDoubleClick= 2,  ///< 双击
        ActivateTrigger    = 3,  ///< 单击
        ActivateMiddleClick= 4   ///< 中键点击
    };

    /// 托盘激活回调：context 为业务上下文，reason 为 ActivationReason
    typedef void (*ActivationHandler)(void* context, int reason);

    /**
     * @brief 接管托盘激活行为（单击/双击/中键）
     *
     * 设置后默认的"双击切换主窗口显隐"不再执行，由业务全权决定
     * （如"单击唤起主窗口"）；传 nullptr 恢复默认行为。
     */
    void setActivationHandler(ActivationHandler handler, void* context);

    /// 把动作仓库中的动作挂到托盘右键菜单；动作须已注册
    bool addAction(const QString& actionId,
                   int order = 100,
                   const QString& owner = QString());

    bool addSeparator(int order = 100, const QString& owner = QString());

    /// 只摘除菜单引用，不删除动作本体
    bool removeAction(const QString& actionId);

    /// UiManager：清理该 owner 的菜单引用与分隔符
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

    /// UiManager：隐藏托盘
    void shutdown() Q_DECL_OVERRIDE;

    /// ActionConsumer：动作从仓库删除时摘除菜单引用
    void detachAction(const QString& actionId) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(TrayManager)

    struct Entry
    {
        QString  actionId;  ///< 分隔符为空
        bool     separator;
        int      order;
        QString  owner;
        QAction* action;
    };

    AppWindow*       m_window;
    QSystemTrayIcon* m_tray;
    QMenu*           m_menu;
    QList<Entry>     m_entries;
    ActivationHandler m_activationHandler;
    void*            m_activationContext;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_TRAY_MANAGER_H
