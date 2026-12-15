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
    /**
     * @brief 构造托盘管理器
     * @param window 所属主界面，托盘默认激活行为作用于它
     */
    explicit TrayManager(AppWindow* window);

    /**
     * @brief 析构托盘管理器
     *
     * 隐藏托盘图标并清理菜单引用，避免 DLL 卸载后残留。
     */
    ~TrayManager() Q_DECL_OVERRIDE;

    /**
     * @brief 查询系统托盘是否可用
     * @return 可用返回 true（部分 Linux 桌面/精简环境不可用）
     */
    static bool isAvailable();

    /**
     * @brief 显示托盘图标
     * @param iconPath 图标资源路径；为空时使用主窗口图标
     * @param tooltip  悬停提示文本
     * @return 显示成功返回 true；系统托盘不可用或图标加载失败返回 false
     * @note 重复调用幂等
     */
    bool activate(const QString& iconPath = QString(),
                  const QString& tooltip = QString());

    /**
     * @brief 隐藏托盘图标
     *
     * 保留菜单配置，可再次 activate()。
     */
    void deactivate();

    /**
     * @brief 查询托盘图标是否已显示
     * @return 已激活返回 true
     */
    bool isActive() const;

    /**
     * @brief 弹出气泡通知
     * @param title     通知标题
     * @param text      通知正文
     * @param timeoutMs 显示时长（毫秒）
     * @note 托盘未激活时静默忽略
     */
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
     * @param handler 激活回调；传 nullptr 恢复默认行为
     * @param context 回调上下文，原样传给 handler
     *
     * 设置后默认的"双击切换主窗口显隐"不再执行，由业务全权决定
     * （如"单击唤起主窗口"）。
     */
    void setActivationHandler(ActivationHandler handler, void* context);

    /**
     * @brief 把动作仓库中的动作挂到托盘右键菜单
     * @param actionId 动作 id，须已在 ActionManager 注册
     * @param order    菜单内排序，值小者靠前
     * @param owner    资源归属名（插件 json name）
     * @return 挂接成功返回 true；动作不存在返回 false
     */
    bool addAction(const QString& actionId,
                   int order = 100,
                   const QString& owner = QString());

    /**
     * @brief 在托盘右键菜单中插入分隔符
     * @param order 菜单内排序，值小者靠前
     * @param owner 资源归属名（插件 json name）
     * @return 插入成功返回 true
     */
    bool addSeparator(int order = 100, const QString& owner = QString());

    /**
     * @brief 只摘除托盘中该动作的菜单引用
     * @param actionId 动作 id
     * @return 摘除成功返回 true；引用不存在返回 false
     * @note 不删除动作本体
     */
    bool removeAction(const QString& actionId);

    /**
     * @brief 回收某插件的托盘菜单资源
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现：清理该 owner 的菜单引用与分隔符
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

    /**
     * @brief 隐藏托盘
     * @note UiManager 接口实现，AppWindow 关闭前调用
     */
    void shutdown() Q_DECL_OVERRIDE;

    /**
     * @brief 动作从仓库删除时摘除托盘菜单引用
     * @param actionId 即将删除的动作 id
     * @note ActionConsumer 接口实现
     */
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
