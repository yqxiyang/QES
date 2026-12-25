#ifndef QES_PERMISSION_MANAGER_H
#define QES_PERMISSION_MANAGER_H

#include "PermissionCore_global.h"
#include "PermissionTypes.h"

#include <QObject>
#include <QString>

class PermissionBridge;

// ======================================================================
// PermissionManager — 权限核心对外门面（GUI 线程）
// ======================================================================
// 提供两类接口：
//   1. 只读 API：isLoggedIn / currentUser / users / roles / permissionPoints /
//      hasPermission(key) ... 直接读权限核心内存快照与代码注册表；
//   2. 命令门面：login()/addUser() 等把动作交给核心库内部的后台执行器
//      PermissionBridge，落库在核心库自持的后台线程执行，结果回调 onXxx()
//      再由 Qt 信号通知界面；QObject 连接保证槽在 GUI 线程执行。
//
// start()/stop() 由 Application 在启动阶段固定调用（不依赖 PermissionPlugin
// 是否启用）：start 直接用 Storage 的全局连接（全局数据库由 Application 启动时
// 按 QESRuntime.json 配置一次，权限库不持有也不修改数据库连接配置），建表、
// 按需播种并校验解锁串：
//   * 传入的 bypassToken 与数据库首次初始化生成的加密解锁串匹配时，进入
//     bypass 状态（isBypassed()=true）：跳过权限加载，checkPermission() 一律
//     Allowed，各插件不显示登录窗与权限门禁；
//   * 未配置/配置错误时强制激活权限校验（isActive()=true），未登录或无授权
//     一律 Denied；
//   * 未启动或初始化失败时 fail-closed：checkPermission() 返回 Denied，
//     不会因为核心不可用而放行。
//   * 仅管理员（内置 admin 或拥有 "*" 的管理员角色）可查看/轮换/吊销
//     解锁串，控制是否加载权限管理。
// ======================================================================

class PERMISSIONCORE_EXPORT PermissionManager : public QObject
{
    Q_OBJECT

public:
    static PermissionManager* instance();

    // ---------- 生命周期（由 Application 启动时固定调用） ----------
    /// 使用 Storage 已配置的全局连接：建表/迁移、按需播种默认数据、
    /// 校验解锁串；bypassToken 与库中加密解锁串匹配时跳过权限加载，
    /// 否则启动后台执行器并激活权限校验。全局数据库未配置或迁移失败返回 false
    bool start(bool seedOnStart = true, const QString& bypassToken = QString());
    /// 停止后台执行器、清空内存快照；不关闭 Storage 的全局连接；幂等
    void stop();
    /// 权限校验是否处于激活状态（正常登录/授权模式）
    bool isActive() const { return m_active; }
    /// 是否因合法解锁串而跳过权限加载（管理员可控的维护模式）
    bool isBypassed() const { return m_bypassed; }
    QString lastError() const;

    // ---------- 只读快照（线程安全，可在任意线程调用） ----------
    bool   isLoggedIn() const;
    UserInfo currentUser() const;
    QList<UserInfo>         users() const;
    QList<RoleInfo>         roles() const;
    /// 当前代码注册的全部权限点（内存目录，按 key 排序）
    QList<PermissionPoint>  permissionPoints() const;
    PermissionPoint         permissionPoint(const QString& key) const;
    QList<PermissionPoint>  permissionsOfCurrentUser() const;

    /// 完整权限判定：合法解锁串跳过 -> Allowed；未激活/启动失败 -> Denied；
    /// 权限点未注册 -> NotExist；未登录/无授权 -> Denied
    PermissionResult checkPermission(const QString& permissionKey) const;
    bool hasPermission(const QString& permissionKey) const
    { return checkPermission(permissionKey) == PermissionResult::Allowed; }

    // ---------- 权限加载开关（仅管理员可操作） ----------
    /// 当前登录用户是否可以管理权限加载开关（内置 admin 或管理员角色）
    bool canManageBypass() const;
    /// 查看当前解锁串明文（非管理员返回空）
    QString currentBypassToken() const;
    /// 生成新的解锁串（旧串立即失效）；新明文通过 bypassTokenGenerated 返回
    void rotateBypassToken();
    /// 吊销解锁串（下次启动强制加载权限管理）；结果通过 bypassTokenRevoked 返回
    void revokeBypassToken();

    // ---------- 命令（异步执行，结果看信号） ----------
    void login(const QString& userName, const QString& password);
    void logout();
    void addUser(const UserInfo& user);
    void updateUser(const UserInfo& user);
    void removeUser(quint32 userId);
    void addRole(const RoleInfo& role);
    void updateRole(const RoleInfo& role);
    void removeRole(quint32 roleId);
    /// 运行时注册/撤销权限点：只改内存注册表并通知界面刷新
    void registerPoint(const PermissionPoint& point);
    void unregisterPoint(const QString& permissionKey);
    void refresh();
    /// 重新广播当前权限点目录（供绑定 API 注册新点后调用）
    void notifyPermissionPointsChanged();

    // ---------- 结果入口：由 PermissionBridge 调用 ----------
    void onReady(const QString& databasePath);
    void onLoginResult(bool success, const UserInfo& user, const QString& message);
    void onChanged(const QString& reason);
    void onUsers(const QList<UserInfo>& users);
    void onRoles(const QList<RoleInfo>& roles);
    void onPoints(const QList<PermissionPoint>& points);
    void onError(const QString& message);
    void onBypassTokenGenerated(const QString& token);
    void onBypassTokenRevoked(bool success, const QString& error);

signals:
    void activeChanged(bool active);
    void bypassChanged(bool bypassed);
    /// 管理员生成/查看解锁串的结果：token 为明文，写入 QESRuntime.json 后重启生效
    void bypassTokenGenerated(const QString& token);
    /// 管理员吊销解锁串的结果：成功时配置中的旧串在下次启动后失效
    void bypassTokenRevoked(bool success, const QString& error);
    /// 权限系统就绪；database 为 Storage 全局连接指向的库标识（路径或库名）
    void ready(const QString& database);
    void loginSucceeded(const UserInfo& user);
    void loginFailed(const QString& message);
    void loggedOut();
    /// 数据变更通知：reason 为 users / roles / points / login / logout
    void dataChanged(const QString& reason);
    void usersChanged(const QList<UserInfo>& users);
    void rolesChanged(const QList<RoleInfo>& roles);
    void pointsChanged(const QList<PermissionPoint>& points);
    void errorOccurred(const QString& message);

private:
    explicit PermissionManager(QObject* parent = nullptr);
    ~PermissionManager() override;

    bool              m_active = false;
    bool              m_bypassed = false;   ///< 合法解锁串：跳过权限加载
    PermissionBridge* m_bridge = nullptr;   ///< 由本对象 new 并负责 delete
};

#endif // QES_PERMISSION_MANAGER_H
