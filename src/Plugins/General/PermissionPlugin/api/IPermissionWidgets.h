#ifndef QES_PERMISSION_IWIDGETS_H
#define QES_PERMISSION_IWIDGETS_H

#include "Permission_global.h"
#include "PermissionTypes.h"

#include <QObject>
#include <QWidget>
#include <QString>
#include <QVariantMap>
#include <QList>
#include <QStringList>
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
// PermissionWidgetFactory — 界面注入/创建注册表（按 owner 归属回收）
// ======================================================================
// 默认创建器在工厂构造时以内置 owner 注册；其它插件用带 owner 的
// register*Widget(owner, creator) 注入自己的界面，卸载时调用
// removeByOwner(owner) 精确撤回，自动回退到上一个/默认创建器。
// 旧的无 owner register*Widget(creator) 保留兼容，归属为 "__override__"。
// 「同一 key 最后一个注册生效」，因此新增插件无需修改既有界面代码。
// ======================================================================
class PERMISSION_EXPORT PermissionWidgetFactory
{
public:
    using LoginCreator  = std::function<ILoginWidget*()>;
    using UserCreator   = std::function<IUserManagerWidget*()>;
    using RoleCreator   = std::function<IRoleManagerWidget*()>;
    using PointCreator  = std::function<IPermissionPointManagerWidget*()>;
    using WidgetCreator = std::function<QObject*()>;

    /// 界面 key：登录 / 用户管理 / 角色管理 / 权限点浏览
    static QStringList widgetKeys();

    static PermissionWidgetFactory* instance();

    /// 按 (key, owner) 注册；已存在同 (key, owner) 则替换 creator
    bool registerWidget(const QString& key, const QString& owner, WidgetCreator creator);
    /// 通用创建入口：取该 key 最后注册的 creator，返回 QObject*（由调用方 cast）
    QObject* createWidget(const QString& key);
    /// 撤回某个 owner 注册的全部界面，返回撤回条数
    int  removeByOwner(const QString& owner);
    bool hasWidget(const QString& key, const QString& owner) const;

    // 推荐：带 owner 的强类型注册（供其它插件注入自定义界面）
    bool registerLoginWidget(const QString& owner, LoginCreator creator);
    bool registerUserManagerWidget(const QString& owner, UserCreator creator);
    bool registerRoleManagerWidget(const QString& owner, RoleCreator creator);
    bool registerPermissionPointWidget(const QString& owner, PointCreator creator);

    // 兼容旧接口：归属固定为 "__override__"
    void registerLoginWidget(LoginCreator creator);
    void registerUserManagerWidget(UserCreator creator);
    void registerRoleManagerWidget(RoleCreator creator);
    void registerPermissionPointWidget(PointCreator creator);

    ILoginWidget*                  createLoginWidget();
    IUserManagerWidget*            createUserManagerWidget();
    IRoleManagerWidget*            createRoleManagerWidget();
    IPermissionPointManagerWidget* createPermissionPointWidget();

private:
    struct Entry
    {
        QString       key;
        QString       owner;
        WidgetCreator creator;
    };

    PermissionWidgetFactory();
    ~PermissionWidgetFactory() = default;

    QList<Entry> m_entries;
};

#endif // QES_PERMISSION_IWIDGETS_H
