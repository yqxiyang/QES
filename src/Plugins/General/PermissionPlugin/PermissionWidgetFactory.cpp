#include "IPermissionWidgets.h"

#include "DefaultLogin.h"
#include "DefaultUserManagerWidget.h"
#include "DefaultRoleManagerWidget.h"
#include "DefaultPermissionPointWidget.h"

#include <QReadWriteLock>

// ======================================================================
// 默认界面注册：直接放在工厂构造函数里，替代原库 DefaultLogin.cpp 中的
// REG_DEFINT + Singleton<REG_DEFINT>::_instance 静态注册器（跨 TU 会被
// COMDAT 折叠，注册是否发生不可靠），也避免静态初始化期就 new QWidget。
// ======================================================================

static QReadWriteLock& factoryLock()
{
    static QReadWriteLock s_lock;
    return s_lock;
}

PermissionWidgetFactory* PermissionWidgetFactory::instance()
{
    static PermissionWidgetFactory s_factory;
    return &s_factory;
}

PermissionWidgetFactory::PermissionWidgetFactory()
{
    m_login = []() -> ILoginWidget*         { return new DefaultLogin(); };
    m_user  = []() -> IUserManagerWidget*   { return new DefaultUserManagerWidget(); };
    m_role  = []() -> IRoleManagerWidget*   { return new DefaultRoleManagerWidget(); };
    m_point = []() -> IPermissionPointManagerWidget* {
        return new DefaultPermissionPointWidget();
    };
}

// 注入替换默认创建器；读接口创建时只在锁内拷贝 creator，实际 new 放在锁外，
// 避免构造界面期间再次访问工厂造成自锁。
void PermissionWidgetFactory::registerLoginWidget(LoginCreator creator)
{
    QWriteLocker locker(&factoryLock());
    m_login = std::move(creator);
}

void PermissionWidgetFactory::registerUserManagerWidget(UserCreator creator)
{
    QWriteLocker locker(&factoryLock());
    m_user = std::move(creator);
}

void PermissionWidgetFactory::registerRoleManagerWidget(RoleCreator creator)
{
    QWriteLocker locker(&factoryLock());
    m_role = std::move(creator);
}

ILoginWidget* PermissionWidgetFactory::createLoginWidget()
{
    LoginCreator creator;
    { QReadLocker locker(&factoryLock()); creator = m_login; }
    return creator ? creator() : nullptr;
}

IUserManagerWidget* PermissionWidgetFactory::createUserManagerWidget()
{
    UserCreator creator;
    { QReadLocker locker(&factoryLock()); creator = m_user; }
    return creator ? creator() : nullptr;
}

IRoleManagerWidget* PermissionWidgetFactory::createRoleManagerWidget()
{
    RoleCreator creator;
    { QReadLocker locker(&factoryLock()); creator = m_role; }
    return creator ? creator() : nullptr;
}

void PermissionWidgetFactory::registerPermissionPointWidget(PointCreator creator)
{
    QWriteLocker locker(&factoryLock());
    m_point = std::move(creator);
}

IPermissionPointManagerWidget* PermissionWidgetFactory::createPermissionPointWidget()
{
    PointCreator creator;
    { QReadLocker locker(&factoryLock()); creator = m_point; }
    return creator ? creator() : nullptr;
}
