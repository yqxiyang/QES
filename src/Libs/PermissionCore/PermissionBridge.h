#ifndef QES_PERMISSION_BRIDGE_H
#define QES_PERMISSION_BRIDGE_H

#include "PermissionTypes.h"

#include <QObject>
#include <QString>
#include <QThread>

#include <atomic>
#include <functional>
#include <memory>

class PermissionManager;

// ======================================================================
// PermissionBridge — 权限核心的后台执行器（核心库内部实现）
// ======================================================================
// 本库是对外发布的独立 DLL，不继承 QES::Module / ServiceModule，
// 也不依赖 QESCore：只通过接口被插件使用，不绑定宿主框架的模块生命周期。
// 这里自持一条具名 QThread 和一个 worker 对象，postToWorker() 用队列调用
// 把落库动作投到该线程，GUI 线程不做 SQL；排队任务用存活标记保护，
// shutdown() 停线程后自动放弃。
// 所有结果通过 PermissionManager::onXxx() 回到门面，再由 Qt 信号排队通知界面。
// ======================================================================
class PermissionBridge : public QObject
{
    Q_OBJECT

public:
    explicit PermissionBridge(PermissionManager* manager, QObject* parent = nullptr);
    ~PermissionBridge() override;

    /// 析构前必须调用：置存活标记为 false 并停止后台线程
    void shutdown();

    void login(const QString& userName, const QString& password);
    void logout();
    void addUser(const UserInfo& user);
    void updateUser(const UserInfo& user);
    void removeUser(quint32 userId);
    void addRole(const RoleInfo& role);
    void updateRole(const RoleInfo& role);
    void removeRole(quint32 roleId);
    void refresh();
    /// 管理员：生成新解锁串（返回明文给界面）
    void rotateBypassToken();
    /// 管理员：吊销解锁串
    void revokeBypassToken();

    /// 由 PermissionManager::start() 末尾调用，回调「数据库已就绪」与快照
    void announceReady(const QString& databasePath);

private:
    /// 把任务投到后台线程；任务执行前检查存活标记，对象销毁后自动放弃
    void postToWorker(std::function<void()> task);
    /// 在后台线程执行一次写操作 op(store, error)：
    /// 成功则广播 reason 对应的最新快照，失败则走 fail() 上报错误
    template <typename Op>
    void runWrite(Op op, const QString& reason);
    void notify(const QString& reason);
    void publishAll();
    void fail(const QString& what);

    PermissionManager*               m_manager = nullptr;   ///< 单例，不持有所有权
    std::shared_ptr<std::atomic_bool> m_alive;
    QThread*                         m_thread = nullptr;    ///< 核心库自持后台线程
    QObject*                         m_worker = nullptr;    ///< 线程亲和对象，任务投递目标
};

#endif // QES_PERMISSION_BRIDGE_H
