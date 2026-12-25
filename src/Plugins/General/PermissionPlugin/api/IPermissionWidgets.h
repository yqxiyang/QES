#ifndef QES_PERMISSION_IWIDGETS_H
#define QES_PERMISSION_IWIDGETS_H

#include "Permission_global.h"
#include "PermissionTypes.h"

#include <QObject>
#include <QWidget>
#include <QString>
#include <QVariantMap>
#include <functional>

// ======================================================================
// 界面注入接口（插件内部导出）
// ======================================================================
// 各接口均为 QObject 派生：信号由 moc 生成实现，具体界面只需持有一个
// QWidget 并把信号转发出去，自定义界面也能安全注入。
//
// 信号一律携带 QVariantMap / 基础类型，配合 PermissionTypes.h 的
// userInfoToMap/userInfoFromMap 使用，避免自定义结构体跨线程排队的
// 元类型注册问题。
// ======================================================================

class PERMISSION_EXPORT ILoginWidget : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    ~ILoginWidget() override = default;

    virtual QWidget* widget() = 0;
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void setMessage(const QString& message) = 0;
    virtual void clear() {}

signals:
    void loginRequested(const QString& userName, const QString& password);
    void canceled();
};

class PERMISSION_EXPORT IUserManagerWidget : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    ~IUserManagerWidget() override = default;

    virtual QWidget* widget() = 0;
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void setUsers(const QList<UserInfo>& users) = 0;
    virtual void setRoles(const QList<RoleInfo>& roles) = 0;

signals:
    void addUserRequested(const QVariantMap& user);
    void updateUserRequested(const QVariantMap& user);
    void removeUserRequested(int userId);
    void refreshRequested();
};

class PERMISSION_EXPORT IRoleManagerWidget : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    ~IRoleManagerWidget() override = default;

    virtual QWidget* widget() = 0;
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void setRoles(const QList<RoleInfo>& roles) = 0;
    virtual void setPermissionPoints(const QList<PermissionPoint>& points) = 0;

signals:
    void addRoleRequested(const QVariantMap& role);
    void updateRoleRequested(const QVariantMap& role);
    void removeRoleRequested(int roleId);
    void refreshRequested();
};

// 权限点只读浏览界面：权限点由功能代码在创建控件处注册，
// 不允许在界面上手工增删改；这里只做查看与刷新。
class PERMISSION_EXPORT IPermissionPointManagerWidget : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    ~IPermissionPointManagerWidget() override = default;

    virtual QWidget* widget() = 0;
    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void setPermissionPoints(const QList<PermissionPoint>& points) = 0;

signals:
    void refreshRequested();
};

// ======================================================================
// PermissionWidgetFactory — 界面注入/创建注册表
// ======================================================================
// 默认创建器在工厂构造时注册；其它插件可 register*Widget() 覆盖默认界面，
// 再取 create*Widget()。
// ======================================================================
class PERMISSION_EXPORT PermissionWidgetFactory
{
public:
    using LoginCreator  = std::function<ILoginWidget*()>;
    using UserCreator   = std::function<IUserManagerWidget*()>;
    using RoleCreator   = std::function<IRoleManagerWidget*()>;
    using PointCreator  = std::function<IPermissionPointManagerWidget*()>;

    static PermissionWidgetFactory* instance();

    void registerLoginWidget(LoginCreator creator);
    void registerUserManagerWidget(UserCreator creator);
    void registerRoleManagerWidget(RoleCreator creator);
    void registerPermissionPointWidget(PointCreator creator);

    ILoginWidget*                createLoginWidget();
    IUserManagerWidget*          createUserManagerWidget();
    IRoleManagerWidget*          createRoleManagerWidget();
    IPermissionPointManagerWidget* createPermissionPointWidget();

private:
    PermissionWidgetFactory();
    ~PermissionWidgetFactory() = default;

    LoginCreator m_login;
    UserCreator  m_user;
    RoleCreator  m_role;
    PointCreator m_point;
};

#endif // QES_PERMISSION_IWIDGETS_H
