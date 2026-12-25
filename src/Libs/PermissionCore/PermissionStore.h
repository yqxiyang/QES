#ifndef QES_PERMISSION_STORE_H
#define QES_PERMISSION_STORE_H

// ======================================================================
// PermissionStore — 权限数据的存储与内存快照（核心库内部实现）
// ======================================================================
//   * 数据读写全部走 Storage ORM（PermissionSchema.h 中的 Entity 实体）：
//       insert()/update()/remove()/find()/all()/query()，不再拼 Builder；
//   * 不持有数据库配置、不建独立 manager：直接用 Application 启动时已
//     configure 好的 Storage::Orm 全局连接，程序里只有一份全局数据库配置；
//   * 事务用 Storage::Transaction / Orm::transaction，成功后 reload() 一次性
//     替换快照；读操作只加读锁，内部不再调用其它加锁方法（避免嵌套死锁）；
//   * 只持久化用户、角色、用户-角色、角色-权限 key 四张关系表；
//     权限点目录来自代码注册表，不落库。
// ======================================================================

#include "PermissionTypes.h"

#include <QHash>
#include <QMap>
#include <QReadWriteLock>
#include <QString>
#include <QStringList>
#include <functional>

namespace Permission {

class PermissionStore
{
public:
    static PermissionStore& instance();

    /// 用 Storage 全局连接建表/迁移并加载快照；全局数据库未配置时失败
    bool initialize();
    /// 只清空内存快照（不关闭 Storage 全局连接）
    void close();
    QString lastError() const;
    /// 当前全局连接指向的库标识（路径或库名），供 ready 信号展示
    QString databaseLabel() const;

    // ---------- 只读快照（线程安全） ----------
    QList<UserInfo> users() const;
    QList<RoleInfo> roles() const;
    UserInfo        userByName(const QString& userName) const;
    UserInfo        currentUser() const;
    bool            isLoggedIn() const;

    /// 完整权限判定：权限点未注册 -> NotExist；未登录或无角色授权 -> Denied
    PermissionResult checkPermission(const QString& permissionKey) const;

    // ---------- 写操作（由后台线程调用） ----------
    bool login(const QString& userName, const QString& password,
               UserInfo* out, QString* error);
    void logout();

    bool addUser(const UserInfo& user, QString* error);
    bool updateUser(const UserInfo& user, QString* error);
    bool removeUser(quint32 userId, QString* error);
    bool addRole(const RoleInfo& role, QString* error);
    bool updateRole(const RoleInfo& role, QString* error);
    bool removeRole(quint32 roleId, QString* error);

    /// 幂等补种默认「普通用户」角色与 test 账号（由插件 seedOnStart 参数决定）；
    /// 内置 admin 与「管理员」角色由 ensureBuiltinAdmin() 保证
    bool seedIfEmpty();
    /// 从库重新加载到内存快照
    void reload();

    // ---------- 权限加载开关（加密解锁串） ----------
    // 首次启动（数据库中无解锁串记录）生成随机解锁串，加密后写入
    // permission_settings 表；只有 QESRuntime.json 顶层 permissionBypassToken
    // 与该串一致时才允许跳过权限加载，否则强制启用登录与权限校验。
    /// 校验配置中的明文解锁串是否与库中加密串一致
    bool verifyBypassToken(const QString& plainToken) const;
    /// 首次初始化：库中无解锁串时生成并加密写入；已存在则加载到内存缓存
    bool ensureBypassToken();
    /// 当前登录用户是否管理员（内置 admin 或持有 "*" 权限的启用角色）
    bool isCurrentUserAdmin() const;
    /// 管理员查看当前解锁串明文（非管理员返回空）
    QString currentBypassToken() const;
    /// 管理员操作：轮换解锁串（旧串立即失效），outToken 返回新明文
    bool rotateBypassToken(QString* outToken, QString* error);
    /// 管理员操作：吊销解锁串（清空记录，下次启动重新生成随机串）
    bool revokeBypassToken(QString* error);

private:
    PermissionStore() = default;
    ~PermissionStore() = default;

    using Body = std::function<bool()>;

    bool migrateAll();
    /// 旧版 permission_points/自增 id 授权表重建后，补回内置管理员角色的超级权限
    bool grantSuperToAdminRole();
    /// 启动自检/修复：保证内置 admin 账号绑定管理员角色，且管理员角色恒为启用并仅持有 "*"
    bool ensureBuiltinAdmin();
    /// 在事务中执行 body；失败回滚并记录 lastError
    bool transact(const Body& body);
    /// 事务 + 成功后 reload，失败时把 lastError 写入 error
    bool mutate(const Body& body, QString* error);
    void setError(const QString& err);
    /// 要求调用方已持有读锁
    PermissionResult checkUnlocked(const QString& permissionKey) const;

    QString                          m_lastError;

    mutable QReadWriteLock          m_lock;
    QMap<quint32, UserInfo>         m_users;
    QMap<quint32, RoleInfo>         m_roles;
    UserInfo                        m_current;
    bool                            m_loggedIn = false;
    /// 库中解锁串密文与当前明文（initialize()/rotate/revoke 时同步，受 m_lock 保护）
    QString                         m_bypassCipher;
    QString                         m_bypassPlain;
};

} // namespace Permission

#endif // QES_PERMISSION_STORE_H
