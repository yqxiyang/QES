#ifndef QES_PERMISSION_DEFAULTADMINCENTERWIDGET_H
#define QES_PERMISSION_DEFAULTADMINCENTERWIDGET_H

#include <QObject>

namespace QES { namespace frameless { class FramelessDialog; } }

class IUserManagerWidget;
class IRoleManagerWidget;
class IPermissionPointManagerWidget;
class DefaultBypassSwitchWidget;
class QListWidget;
class QStackedWidget;

// ======================================================================
// DefaultAdminCenterWidget — 权限管理组装主界面（插件内部实现）
// ======================================================================
// 一个无边框工具窗，左侧导航切换「用户管理 / 角色管理 / 权限点管理 / 权限开关」，
// 右侧 QStackedWidget 承载三个由 PermissionWidgetFactory 创建的子界面与
// 权限加载开关页（仅管理员可操作）。这样其它插件注入的自定义用户/角色/
// 权限点界面也会自动被组装进来。数据接线由 PermissionClient 统一完成，
// 本类只负责布局与页面切换。
// ======================================================================
class DefaultAdminCenterWidget : public QObject
{
    Q_OBJECT
public:
    explicit DefaultAdminCenterWidget(QObject* parent = nullptr);
    ~DefaultAdminCenterWidget() override;

    void show();
    void hide();
    void setCurrentPage(int index);

    IUserManagerWidget*            userWidget() const { return m_users; }
    IRoleManagerWidget*            roleWidget() const { return m_roles; }
    IPermissionPointManagerWidget* pointWidget() const { return m_points; }
    DefaultBypassSwitchWidget*     bypassWidget() const { return m_bypass; }

private:
    QES::frameless::FramelessDialog* m_shell  = nullptr;  ///< 无边框工具窗外壳
    QListWidget*                     m_nav    = nullptr;  ///< 左侧导航
    QStackedWidget*                  m_stack  = nullptr;  ///< 右侧页面容器
    IUserManagerWidget*              m_users  = nullptr;
    IRoleManagerWidget*              m_roles  = nullptr;
    IPermissionPointManagerWidget*   m_points = nullptr;
    DefaultBypassSwitchWidget*       m_bypass = nullptr;
};

#endif // QES_PERMISSION_DEFAULTADMINCENTERWIDGET_H
