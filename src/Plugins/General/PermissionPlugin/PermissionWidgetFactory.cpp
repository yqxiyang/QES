#include "IPermissionWidgets.h"

#include "DefaultLogin.h"
#include "DefaultUserManagerWidget.h"
#include "DefaultRoleManagerWidget.h"
#include "DefaultPermissionPointWidget.h"

#include <QReadWriteLock>

// ======================================================================
// 按 owner 归属的界面注册表
// ======================================================================
// 默认创建器在工厂构造时以内置 owner 注册；其它插件用带 owner 的
// register*Widget() 注入自定义界面，卸载时 removeByOwner() 精确撤回，
// 自动回退到上一个/默认创建器。避免静态注册器跨 TU 折叠问题，也不在
// 静态初始化期构造 QWidget。
// ======================================================================

namespace {
const char kKeyLogin[]      = "login";
const char kKeyUser[]       = "user";
const char kKeyRole[]       = "role";
const char kKeyPoint[]      = "point";
const char kOwnerBuiltin[]  = "__builtin__";
const char kOwnerOverride[] = "__override__";
}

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

QStringList PermissionWidgetFactory::widgetKeys()
{
    return QStringList()
            << QString::fromLatin1(kKeyLogin)
            << QString::fromLatin1(kKeyUser)
            << QString::fromLatin1(kKeyRole)
            << QString::fromLatin1(kKeyPoint);
}

PermissionWidgetFactory::PermissionWidgetFactory()
{
    registerWidget(QString::fromLatin1(kKeyLogin), QString::fromLatin1(kOwnerBuiltin),
                   []() -> QObject* { return new DefaultLogin(); });
    registerWidget(QString::fromLatin1(kKeyUser), QString::fromLatin1(kOwnerBuiltin),
                   []() -> QObject* { return new DefaultUserManagerWidget(); });
    registerWidget(QString::fromLatin1(kKeyRole), QString::fromLatin1(kOwnerBuiltin),
                   []() -> QObject* { return new DefaultRoleManagerWidget(); });
    registerWidget(QString::fromLatin1(kKeyPoint), QString::fromLatin1(kOwnerBuiltin),
                   []() -> QObject* { return new DefaultPermissionPointWidget(); });
}

bool PermissionWidgetFactory::registerWidget(const QString& key, const QString& owner,
                                             WidgetCreator creator)
{
    if (key.isEmpty() || owner.isEmpty() || !creator) {
        return false;
    }
    QWriteLocker locker(&factoryLock());
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).key == key && m_entries.at(i).owner == owner) {
            m_entries[i].creator = std::move(creator);
            return true;
        }
    }
    Entry e;
    e.key     = key;
    e.owner   = owner;
    e.creator = std::move(creator);
    m_entries.append(e);
    return true;
}

QObject* PermissionWidgetFactory::createWidget(const QString& key)
{
    WidgetCreator creator;
    {
        QReadLocker locker(&factoryLock());
        // 后注册的生效（含内置默认），撤回后自动回退到前一个
        for (int i = m_entries.size() - 1; i >= 0; --i) {
            if (m_entries.at(i).key == key) {
                creator = m_entries.at(i).creator;
                break;
            }
        }
    }
    return creator ? creator() : nullptr;
}

int PermissionWidgetFactory::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }
    QWriteLocker locker(&factoryLock());
    int removed = 0;
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).owner == owner) {
            m_entries.removeAt(i);
            ++removed;
        }
    }
    return removed;
}

bool PermissionWidgetFactory::hasWidget(const QString& key, const QString& owner) const
{
    QReadLocker locker(&factoryLock());
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).key == key && m_entries.at(i).owner == owner) {
            return true;
        }
    }
    return false;
}

bool PermissionWidgetFactory::registerLoginWidget(const QString& owner, LoginCreator creator)
{
    return registerWidget(QString::fromLatin1(kKeyLogin), owner,
                          [creator]() -> QObject* { return creator ? creator() : nullptr; });
}

bool PermissionWidgetFactory::registerUserManagerWidget(const QString& owner, UserCreator creator)
{
    return registerWidget(QString::fromLatin1(kKeyUser), owner,
                          [creator]() -> QObject* { return creator ? creator() : nullptr; });
}

bool PermissionWidgetFactory::registerRoleManagerWidget(const QString& owner, RoleCreator creator)
{
    return registerWidget(QString::fromLatin1(kKeyRole), owner,
                          [creator]() -> QObject* { return creator ? creator() : nullptr; });
}

bool PermissionWidgetFactory::registerPermissionPointWidget(const QString& owner, PointCreator creator)
{
    return registerWidget(QString::fromLatin1(kKeyPoint), owner,
                          [creator]() -> QObject* { return creator ? creator() : nullptr; });
}

void PermissionWidgetFactory::registerLoginWidget(LoginCreator creator)
{
    registerLoginWidget(QString::fromLatin1(kOwnerOverride), std::move(creator));
}

void PermissionWidgetFactory::registerUserManagerWidget(UserCreator creator)
{
    registerUserManagerWidget(QString::fromLatin1(kOwnerOverride), std::move(creator));
}

void PermissionWidgetFactory::registerRoleManagerWidget(RoleCreator creator)
{
    registerRoleManagerWidget(QString::fromLatin1(kOwnerOverride), std::move(creator));
}

void PermissionWidgetFactory::registerPermissionPointWidget(PointCreator creator)
{
    registerPermissionPointWidget(QString::fromLatin1(kOwnerOverride), std::move(creator));
}

template<typename T>
static T* castCreated(QObject* obj)
{
    T* typed = qobject_cast<T*>(obj);
    if (!typed) {
        delete obj;
    }
    return typed;
}

ILoginWidget* PermissionWidgetFactory::createLoginWidget()
{
    return castCreated<ILoginWidget>(createWidget(QString::fromLatin1(kKeyLogin)));
}

IUserManagerWidget* PermissionWidgetFactory::createUserManagerWidget()
{
    return castCreated<IUserManagerWidget>(createWidget(QString::fromLatin1(kKeyUser)));
}

IRoleManagerWidget* PermissionWidgetFactory::createRoleManagerWidget()
{
    return castCreated<IRoleManagerWidget>(createWidget(QString::fromLatin1(kKeyRole)));
}

IPermissionPointManagerWidget* PermissionWidgetFactory::createPermissionPointWidget()
{
    return castCreated<IPermissionPointManagerWidget>(createWidget(QString::fromLatin1(kKeyPoint)));
}
