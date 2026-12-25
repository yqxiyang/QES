#ifndef QES_PERMISSION_TYPES_H
#define QES_PERMISSION_TYPES_H

#include "PermissionCore_global.h"

#include <QString>
#include <QStringList>
#include <QList>
#include <QDateTime>
#include <QVariantMap>
#include <QMetaType>

// ======================================================================
// 权限模块公共数据类型
// ======================================================================
// 所有标量都带默认值，保证默认构造出的 UserInfo/RoleInfo/PermissionPoint
// 是确定的无效值（id/key 为空），而不是未初始化随机值。
//
// 权限点身份使用稳定 key（permissionKey，如 "settings.open"），展示名
// permissionPointName 只用于界面显示；角色授权保存的是 key 字符串，
// 因此代码增删权限点、改展示名都不需要同步数据库。
// ======================================================================

enum class PermissionType {
    Button = 0,     // 按钮
    Menu,           // 菜单
    Page,           // 页面
    Operation,      // 操作
    Group           // 分组节点（如插件根节点，可整体勾选授权）
};

enum class PermissionResult {
    Allowed,        // 允许
    Denied,         // 拒绝
    NotExist        // 权限点不存在
};

struct UserInfo
{
    quint32       userId = 0;
    QString       userName;
    QString       displayName;
    QString       passwordHash;
    QList<quint32> roleIds;
    bool          enabled = true;
    QString       description;
    QDateTime     createdAt;
    QDateTime     updatedAt;

    bool isValid() const { return userId != 0; }
};

struct RoleInfo
{
    quint32       roleId = 0;
    QString       roleName;
    QString       description;
    bool          enabled = true;
    /// 该角色被授权的权限点 key 集合（不含无效权限点判定，交运行时过滤）
    QStringList   permissionKeys;
    QDateTime     createdAt;
    QDateTime     updatedAt;

    bool isValid() const { return roleId != 0; }
};

struct PermissionPoint
{
    QString        permissionKey;          ///< 稳定唯一标识（代码契约）
    QString        permissionPointName;    ///< 展示名称
    PermissionType permissionType = PermissionType::Operation;
    QString        parentKey;              ///< 父级权限点 key，空表示顶级
    QString        path;
    QString        description;

    bool isValid() const { return !permissionKey.isEmpty(); }
};

Q_DECLARE_METATYPE(UserInfo)
Q_DECLARE_METATYPE(RoleInfo)
Q_DECLARE_METATYPE(PermissionPoint)
Q_DECLARE_METATYPE(QList<UserInfo>)
Q_DECLARE_METATYPE(QList<RoleInfo>)
Q_DECLARE_METATYPE(QList<PermissionPoint>)

namespace Permission {

/// 超级权限 key：角色拥有 "*" 即拥有全部已注册权限点（内置管理员角色默认拥有）
inline QString superPermissionKey() { return QStringLiteral("*"); }

/// 内置管理员账号与角色：账号默认绑定该角色，角色的 "*" 权限受保护不可修改
inline QString builtinAdminUserName() { return QStringLiteral("admin"); }
inline QString builtinAdminRoleName() { return QStringLiteral("管理员"); }

/// 密码摘要：sha256(salt + ":" + plain)。salt 建议用用户名，
/// 这样同名不同盐不会得到相同摘要；返回的串不含明文。
PERMISSIONCORE_EXPORT QString hashPassword(const QString& plain,
                                           const QString& salt = QStringLiteral("qes"));

// 界面/事件边界只用 QVariantMap 传递用户与角色（跨 DLL 不需注册自定义类型）；
PERMISSIONCORE_EXPORT QVariantMap userInfoToMap(const UserInfo& u);
PERMISSIONCORE_EXPORT UserInfo    userInfoFromMap(const QVariantMap& m);
PERMISSIONCORE_EXPORT QVariantMap roleInfoToMap(const RoleInfo& r);
PERMISSIONCORE_EXPORT RoleInfo    roleInfoFromMap(const QVariantMap& m);

/// 权限类型的中文/英文展示名（界面只读展示用）
PERMISSIONCORE_EXPORT QString permissionTypeName(PermissionType t);

} // namespace Permission

#endif // QES_PERMISSION_TYPES_H
