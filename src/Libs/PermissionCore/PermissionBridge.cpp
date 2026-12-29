#include "PermissionBridge.h"

#include "PermissionManager.h"
#include "PermissionStore.h"

#include <QDebug>
#include <QHash>
#include <QMetaObject>

namespace {

Permission::PermissionStore& store()
{ return Permission::PermissionStore::instance(); }

} // namespace

PermissionBridge::PermissionBridge(PermissionManager* manager, QObject* parent)
    : QObject(parent)
    , m_manager(manager)
    , m_alive(std::make_shared<std::atomic_bool>(true))
{
    m_thread = new QThread;
    m_thread->setObjectName(QStringLiteral("PermissionCoreWorker"));
    m_worker = new QObject;
    m_worker->moveToThread(m_thread);
    m_thread->start();
}

PermissionBridge::~PermissionBridge()
{ shutdown(); }

void PermissionBridge::shutdown()
{
    // 队列里可能还有裸任务：先置 false，它们执行时立即放弃，
    // 避免 delete 之后还触碰 this / 已 close 的 Store。
    m_alive->store(false, std::memory_order_release);
    if (!m_thread)
        return;
    QThread* thread = m_thread;
    QObject* worker = m_worker;
    m_thread = nullptr;
    m_worker = nullptr;
    if (thread->isRunning()) {
        thread->quit();
        thread->wait();
    }
    delete worker;
    delete thread;
    QObject::disconnect(this, nullptr, nullptr, nullptr);
}

void PermissionBridge::postToWorker(std::function<void()> task)
{
    if (!m_thread || !m_thread->isRunning() || !m_worker)
        return;
    std::shared_ptr<std::atomic_bool> alive = m_alive;
    // 不捕获 this：任务生命周期完全由 alive 控制
    QMetaObject::invokeMethod(m_worker, [alive, task]() {
        if (alive->load(std::memory_order_acquire))
            task();
    }, Qt::QueuedConnection);
}

void PermissionBridge::fail(const QString& what)
{
    qWarning() << "PermissionCore:" << what;
    if (m_manager)
        m_manager->onError(what);
}

void PermissionBridge::notify(const QString& reason)
{
    if (!m_manager)
        return;
    m_manager->onChanged(reason);
    publishAll();
}

void PermissionBridge::publishAll()
{
    if (!m_manager)
        return;
    m_manager->onUsers(store().users());
    m_manager->onRoles(store().roles());
    m_manager->onPoints(m_manager->permissionPoints());
}

// ---------------------------------------------------------------- 命令投递

// 登录较特殊：除通知结果外还要把成功/失败分别回调 onLoginResult，供登录窗展示错误
void PermissionBridge::login(const QString& userName, const QString& password)
{
    postToWorker([this, userName, password]() {
        UserInfo user;
        QString error;
        const bool ok = store().login(userName, password, &user, &error);
        if (m_manager)
            m_manager->onLoginResult(ok, user, error);
        if (ok)
            qDebug() << "PermissionCore: 登录成功" << userName;
    });
}

void PermissionBridge::logout()
{
    postToWorker([this]() {
        store().logout();
        notify(QStringLiteral("logout"));
    });
}

template <typename Op>
void PermissionBridge::runWrite(Op op, const QString& reason)
{
    postToWorker([this, op, reason]() {
        QString error;
        if (!op(store(), &error)) {
            fail(error);
            return;
        }
        notify(reason);
    });
}

void PermissionBridge::addUser(const UserInfo& user)
{
    runWrite([user](Permission::PermissionStore& s, QString* error) {
        return s.addUser(user, error);
    }, QStringLiteral("users"));
}

void PermissionBridge::updateUser(const UserInfo& user)
{
    runWrite([user](Permission::PermissionStore& s, QString* error) {
        return s.updateUser(user, error);
    }, QStringLiteral("users"));
}

void PermissionBridge::removeUser(quint32 userId)
{
    runWrite([userId](Permission::PermissionStore& s, QString* error) {
        return s.removeUser(userId, error);
    }, QStringLiteral("users"));
}

void PermissionBridge::addRole(const RoleInfo& role)
{
    runWrite([role](Permission::PermissionStore& s, QString* error) {
        return s.addRole(role, error);
    }, QStringLiteral("roles"));
}

void PermissionBridge::updateRole(const RoleInfo& role)
{
    runWrite([role](Permission::PermissionStore& s, QString* error) {
        return s.updateRole(role, error);
    }, QStringLiteral("roles"));
}

void PermissionBridge::removeRole(quint32 roleId)
{
    runWrite([roleId](Permission::PermissionStore& s, QString* error) {
        return s.removeRole(roleId, error);
    }, QStringLiteral("roles"));
}

// 仅重新广播内存快照（不重新查库），界面点「刷新」或首次打开管理页时调用
void PermissionBridge::refresh()
{
    postToWorker([this]() { publishAll(); });
}

void PermissionBridge::rotateBypassToken()
{
    postToWorker([this]() {
        QString token;
        QString error;
        if (!store().rotateBypassToken(&token, &error)) {
            fail(error);
            return;
        }
        if (m_manager)
            m_manager->onBypassTokenGenerated(token);
    });
}

void PermissionBridge::revokeBypassToken()
{
    postToWorker([this]() {
        QString error;
        if (!store().revokeBypassToken(&error)) {
            fail(error);
            return;
        }
        if (m_manager)
            m_manager->onBypassTokenRevoked(true, QString());
    });
}

void PermissionBridge::announceReady(const QString& databasePath)
{
    postToWorker([this, databasePath]() {
        if (m_manager)
            m_manager->onReady(databasePath);
        publishAll();
    });
}
