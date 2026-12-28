#ifndef QES_PERMISSION_DEFAULTADMINCENTERWIDGET_H
#define QES_PERMISSION_DEFAULTADMINCENTERWIDGET_H

#include <QObject>

namespace QES { namespace frameless { class FramelessDialog; } }

class IUserManagerWidget;
class IRoleManagerWidget;
class IPermissionPointManagerWidget;
class DefaultBypassSwitchWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QStackedWidget;

// 权限管理入口按钮对应的无边框弹窗。
// 左侧导航以「权限管理」为父节点，用户管理/角色管理等是子页面；
// 子页面按各自权限点过滤，右侧 QStackedWidget 只显示有权限的页面。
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

private slots:
    void refreshAccess();

private:
    bool canAccessPage(int index) const;
    int  firstAccessiblePage() const;

    QES::frameless::FramelessDialog* m_shell  = nullptr;
    QTreeWidget*                     m_nav    = nullptr;
    QTreeWidgetItem*                 m_root   = nullptr;
    QTreeWidgetItem*                 m_items[4] = {};
    QStackedWidget*                  m_stack  = nullptr;
    IUserManagerWidget*              m_users  = nullptr;
    IRoleManagerWidget*              m_roles  = nullptr;
    IPermissionPointManagerWidget*   m_points = nullptr;
    DefaultBypassSwitchWidget*       m_bypass = nullptr;
};

#endif // QES_PERMISSION_DEFAULTADMINCENTERWIDGET_H
