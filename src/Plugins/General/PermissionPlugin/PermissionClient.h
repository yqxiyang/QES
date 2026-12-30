#ifndef QES_PERMISSION_CLIENT_H
#define QES_PERMISSION_CLIENT_H

#include <QObject>

#include <QESCore/GuiModule.h>
#include <QESCore/MethodRegistry.h>
#include <AppWindowListener.h>

#include <PermissionTypes.h>

namespace QES { namespace ui { class AppWindow; } }

class ILoginWidget;
class IUserManagerWidget;
class IRoleManagerWidget;
class IPermissionPointManagerWidget;
class DefaultAdminCenterWidget;
class DefaultBypassSwitchWidget;
class QToolButton;

// ======================================================================
// PermissionClient — 界面与 PermissionManager 之间的信号适配层（GUI 线程）
// ======================================================================
// 由 PermissionWidgetFactory 创建登录窗与权限管理组装界面（内含用户管理、
// 角色管理、权限点管理三个子页面与权限加载开关页），统一把界面信号接到
// PermissionManager 的命令门面，再把 Manager 的快照信号分发回各界面。
//
// 同时承担首屏门禁的 GUI 侧收尾：登录成功放开 AppWindow 准入并请求
// showMode，把「权限管理」入口挂到 Frameless 工具目录；登出收回准入、
// 隐藏主界面并撤下工具目录入口；取消/关闭登录窗退出应用。
// 若本次启动检测到合法解锁串（Manager::isBypassed()），则不启用首屏
// 门禁与登录窗，界面直接可用。
// 权限核心生命周期由 Application 固定管理，本类不启动/停止核心。
// ======================================================================
class PermissionClient : public QObject,
                         public QES::GuiModule,
                         public QES::ui::AppWindowListener
{
    Q_OBJECT
    QES_CLASS(PermissionClient)

    PB(showMode, void*)

public:
    explicit PermissionClient(QObject* parent = nullptr);
    ~PermissionClient() Q_DECL_OVERRIDE;

    // AppWindowListener interface
    void onWindowReady(QES::ui::AppWindow& shell) Q_DECL_OVERRIDE;

    /// 析构前调用：断开所有接线、释放界面并停止权限核心
    void shutdown();

    void showLogin();
    void showAdminCenter(int page = 0);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void createWidgets();
    /// 按当前登录身份与运行状态刷新「权限开关」页（token/状态/可用性）
    void refreshBypassPage();
    /// 登录成功后把用户名写入 Frameless 默认工具目录根节点标题；未登录传空以恢复默认标题
    void syncToolTreeRoot();
    void installAdminToolButton();
    void removeAdminToolButton();
    void updateAdminToolButton();
    void onLoginSucceeded();
    void onLoggedOut();
    void onLoginCanceled();

    ILoginWidget*                  m_login  = nullptr;
    DefaultAdminCenterWidget*      m_admin  = nullptr;
    IUserManagerWidget*            m_users  = nullptr;
    IRoleManagerWidget*            m_roles  = nullptr;
    IPermissionPointManagerWidget* m_points = nullptr;
    DefaultBypassSwitchWidget*     m_bypass = nullptr;
    QToolButton*                   m_adminBtn = nullptr;
    bool                           m_exiting = false;
};

#endif // QES_PERMISSION_CLIENT_H
