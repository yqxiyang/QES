#include "PermissionManager.h"
#include "PermissionBridge.h"
#include "PermissionRegistry.h"
#include "PermissionStore.h"

#include <QDebug>

PermissionManager* PermissionManager::instance()
{
    static PermissionManager s_manager;
    return &s_manager;
}

PermissionManager::PermissionManager(QObject* parent)
    : QObject(parent)
{
    qRegisterMetaType<UserInfo>("UserInfo");
    qRegisterMetaType<RoleInfo>("RoleInfo");
    qRegisterMetaType<PermissionPoint>("PermissionPoint");
    qRegisterMetaType<QList<UserInfo>>("QList<UserInfo>");
    qRegisterMetaType<QList<RoleInfo>>("QList<RoleInfo>");
    qRegisterMetaType<QList<PermissionPoint>>("QList<PermissionPoint>");
}

PermissionManager::~PermissionManager()
{ stop(); }

bool PermissionManager::start(bool seedOnStart, const QString& bypassToken)
{
    stop();

    // 不持有数据库配置：直接用 Storage 的全局连接（Application 已 configure 一次）
    Permission::PermissionStore& store = Permission::PermissionStore::instance();
    if (!store.initialize()) {
        emit errorOccurred(store.lastError());
        return false;
    }
    if (seedOnStart && !store.seedIfEmpty()) {
        emit errorOccurred(store.lastError());
        store.close();
        return false;
    }

    // 配置中的解锁串与数据库首次初始化写入的加密串一致：跳过权限加载
    if (store.verifyBypassToken(bypassToken)) {
        m_bypassed = true;
        emit activeChanged(false);
        emit bypassChanged(true);
        qWarning() << "PermissionCore: 解锁串校验通过，已跳过权限加载";
        return true;
    }

    m_bridge = new PermissionBridge(this, this);
    m_active = true;
    emit activeChanged(true);
    // 广播就绪与三张快照（经后台线程排队，结果仍回到 GUI 线程）
    m_bridge->announceReady(store.databaseLabel());
    return true;
}

void PermissionManager::stop()
{
    if (m_bridge) {
        m_bridge->shutdown();
        delete m_bridge;
        m_bridge = nullptr;
    }
    if (m_active) {
        m_active = false;
        emit activeChanged(false);
    }
    if (m_bypassed) {
        m_bypassed = false;
        emit bypassChanged(false);
    }
    Permission::PermissionStore::instance().close();
}

QString PermissionManager::lastError() const
{ return Permission::PermissionStore::instance().lastError(); }

// ---------------------------------------------------------------- 只读

bool PermissionManager::isLoggedIn() const
{ return Permission::PermissionStore::instance().isLoggedIn(); }

UserInfo PermissionManager::currentUser() const
{ return Permission::PermissionStore::instance().currentUser(); }

QList<UserInfo> PermissionManager::users() const
{ return Permission::PermissionStore::instance().users(); }

QList<RoleInfo> PermissionManager::roles() const
{ return Permission::PermissionStore::instance().roles(); }

QList<PermissionPoint> PermissionManager::permissionPoints() const
{ return Permission::PermissionRegistry::instance().points(); }

PermissionPoint PermissionManager::permissionPoint(const QString& key) const
{ return Permission::PermissionRegistry::instance().point(key); }

QList<PermissionPoint> PermissionManager::permissionsOfCurrentUser() const
{
    QList<PermissionPoint> out;
    const QList<PermissionPoint> all = permissionPoints();
    for (const PermissionPoint& p : all) {
        if (hasPermission(p.permissionKey))
            out.append(p);
    }
    return out;
}

PermissionResult PermissionManager::checkPermission(const QString& permissionKey) const
{
    // 仅合法解锁串允许跳过权限加载；核心未启动/初始化失败一律拒绝（fail-closed）
    if (m_bypassed)
        return PermissionResult::Allowed;
    if (!m_active)
        return PermissionResult::Denied;
    return Permission::PermissionStore::instance().checkPermission(permissionKey);
}

bool PermissionManager::canManageBypass() const
{
    return m_active && Permission::PermissionStore::instance().isCurrentUserAdmin();
}

QString PermissionManager::currentBypassToken() const
{
    return m_active ? Permission::PermissionStore::instance().currentBypassToken()
                    : QString();
}

void PermissionManager::rotateBypassToken()
{
    if (!canManageBypass()) {
        emit errorOccurred(QStringLiteral("仅管理员可以设置权限加载开关"));
        return;
    }
    if (m_bridge)
        m_bridge->rotateBypassToken();
}

void PermissionManager::revokeBypassToken()
{
    if (!canManageBypass()) {
        emit errorOccurred(QStringLiteral("仅管理员可以设置权限加载开关"));
        return;
    }
    if (m_bridge)
        m_bridge->revokeBypassToken();
}

// ---------------------------------------------------------------- 命令

void PermissionManager::login(const QString& userName, const QString& password)
{ if (m_bridge) m_bridge->login(userName, password); }

void PermissionManager::logout()
{ if (m_bridge) m_bridge->logout(); }

void PermissionManager::addUser(const UserInfo& user)
{ if (m_bridge) m_bridge->addUser(user); }

void PermissionManager::updateUser(const UserInfo& user)
{ if (m_bridge) m_bridge->updateUser(user); }

void PermissionManager::removeUser(quint32 userId)
{ if (m_bridge) m_bridge->removeUser(userId); }

void PermissionManager::addRole(const RoleInfo& role)
{ if (m_bridge) m_bridge->addRole(role); }

void PermissionManager::updateRole(const RoleInfo& role)
{ if (m_bridge) m_bridge->updateRole(role); }

void PermissionManager::removeRole(quint32 roleId)
{ if (m_bridge) m_bridge->removeRole(roleId); }

void PermissionManager::registerPoint(const PermissionPoint& point)
{
    if (Permission::PermissionRegistry::instance().registerPoint(point))
        notifyPermissionPointsChanged();
}

void PermissionManager::unregisterPoint(const QString& permissionKey)
{
    if (Permission::PermissionRegistry::instance().unregisterPoint(permissionKey))
        notifyPermissionPointsChanged();
}

void PermissionManager::refresh()
{ if (m_bridge) m_bridge->refresh(); }

void PermissionManager::notifyPermissionPointsChanged()
{ emit pointsChanged(permissionPoints()); }

// ---------------------------------------------------------------- 结果入口
// 这些方法只 emit 信号：即便从后台线程进入，Qt 也会把槽排队回 GUI 线程，
// 界面与 PermissionClient 里的 lambda 无需关心线程。

void PermissionManager::onReady(const QString& databasePath)
{ emit ready(databasePath); }

void PermissionManager::onLoginResult(bool success, const UserInfo& user,
                                      const QString& message)
{
    if (success) {
        emit loginSucceeded(user);
        emit dataChanged(QStringLiteral("login"));
    } else {
        emit loginFailed(message);
    }
}

void PermissionManager::onChanged(const QString& reason)
{
    if (reason == QStringLiteral("logout"))
        emit loggedOut();
    emit dataChanged(reason);
}

void PermissionManager::onUsers(const QList<UserInfo>& users)
{ emit usersChanged(users); }

void PermissionManager::onRoles(const QList<RoleInfo>& roles)
{ emit rolesChanged(roles); }

void PermissionManager::onPoints(const QList<PermissionPoint>& points)
{ emit pointsChanged(points); }

void PermissionManager::onError(const QString& message)
{ emit errorOccurred(message); }

void PermissionManager::onBypassTokenGenerated(const QString& token)
{ emit bypassTokenGenerated(token); }

void PermissionManager::onBypassTokenRevoked(bool success, const QString& error)
{
    if (success)
        emit bypassTokenRevoked(true, QString());
    else
        emit errorOccurred(error);
}
