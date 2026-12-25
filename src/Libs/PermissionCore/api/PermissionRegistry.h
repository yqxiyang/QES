#ifndef QES_PERMISSION_REGISTRY_H
#define QES_PERMISSION_REGISTRY_H

#include "PermissionCore_global.h"
#include "PermissionTypes.h"

#include <QMap>
#include <QReadWriteLock>
#include <QSet>
#include <QString>
#include <QStringList>

// ======================================================================
// PermissionRegistry — 运行时「代码声明权限点」的注册表（权限 API）
// ======================================================================
// 权限点的权威来源是代码声明：功能插件在创建控件时用 QES_PERMISSION_BIND
// 同时完成「注册 + 控件守卫」；非控件型权限点也可用
// QES_REGISTER_PERMISSION_POINT 在 DLL 加载时注册，或调用 registerPoint()。
//
// 权限点按 parentKey 组成树：父节点即插件名（PermissionType::Group），
// 子节点是该插件中受控的按钮/菜单/操作。父节点本身也是一个可授权 key：
//   * 勾选父节点 = 全选该插件下所有权限点（含以后新增的子节点）；
//   * 只勾选部分子节点 = 仅授予对应权限段；
//   * 判定时沿 parentKey 向上追溯，命中任一祖先 key 或 "*" 即授权。
// 注册子节点时若 parentKey 尚未注册，注册表会自动补建同名 Group 父节点；
// 插件也可用 QES_REGISTER_PERMISSION_GROUP 显式声明父节点。
//
// 注册表只存内存，不落数据库：角色授权保存的是稳定 permissionKey 字符串，
// 权限判定 = 「已注册的 key 或其祖先」∩「当前用户角色授权的 key」。
// 代码注释掉某个声明后，重启即从注册表消失；数据库里残留的授权记录因
// 「未注册」被自动忽略，无需同步。
// ======================================================================

namespace Permission {

class PERMISSIONCORE_EXPORT PermissionRegistry
{
public:
    static PermissionRegistry& instance();

    /// 注册或按 key 更新一个权限点；key 为空返回 false
    bool registerPoint(const PermissionPoint& point);
    /// 按 key 撤销注册（自动生成的空父分组随之回收）
    bool unregisterPoint(const QString& key);

    PermissionPoint        point(const QString& key) const;
    QList<PermissionPoint> points() const;
    bool                   has(const QString& key) const;
    /// 返回 key 的祖先 key 链（由近及远，不含自身；带环保护）
    QStringList            ancestorKeys(const QString& key) const;

private:
    PermissionRegistry() = default;

    mutable QReadWriteLock         m_lock;
    QMap<QString, PermissionPoint> m_points;
    /// 由子节点 parentKey 自动补建的分组 key（用于子节点全部撤销后回收）
    QSet<QString>                  m_autoGroups;
};

} // namespace Permission

#ifndef QES_CAT_IMPL
#define QES_CAT_IMPL(a, b) a##b
#endif
#ifndef QES_CAT
#define QES_CAT(a, b) QES_CAT_IMPL(a, b)
#endif

/// 声明一个权限树分组节点（通常是插件名），DLL 加载时自动完成运行时注册。
/// 父节点 key 与展示名一般都取插件名；也可以传中文显示名。
#define QES_REGISTER_PERMISSION_GROUP_IMPL(suffix, Key, Name, Desc) \
    namespace { \
    struct QES_CAT(QesAutoRegPermissionGroup_, suffix) { \
        QES_CAT(QesAutoRegPermissionGroup_, suffix)() { \
            PermissionPoint p; \
            p.permissionKey       = QString::fromUtf8(Key); \
            p.permissionPointName = QString::fromUtf8(Name); \
            p.permissionType      = PermissionType::Group; \
            p.description         = QString::fromUtf8(Desc); \
            Permission::PermissionRegistry::instance().registerPoint(p); \
        } \
    }; \
    QES_CAT(QesAutoRegPermissionGroup_, suffix) QES_CAT(s_autoRegPermGroup_, suffix); \
    }

#define QES_REGISTER_PERMISSION_GROUP(Key, Name, Desc) \
    QES_REGISTER_PERMISSION_GROUP_IMPL(__LINE__, Key, Name, Desc)

/// 声明一个非控件型权限点（例如纯操作权限）：DLL 加载时自动完成运行时注册。
/// Key/Name/Type/ParentKey/Path/Desc 分别是稳定 key、展示名、PermissionType、
/// 父级 key（插件名，无父级传 ""）、路径、描述。
#define QES_REGISTER_PERMISSION_POINT_IMPL(suffix, Key, Name, Type, ParentKey, Path, Desc) \
    namespace { \
    struct QES_CAT(QesAutoRegPermissionPoint_, suffix) { \
        QES_CAT(QesAutoRegPermissionPoint_, suffix)() { \
            PermissionPoint p; \
            p.permissionKey       = QString::fromUtf8(Key); \
            p.permissionPointName = QString::fromUtf8(Name); \
            p.permissionType      = Type; \
            p.parentKey           = QString::fromUtf8(ParentKey); \
            p.path                = QString::fromUtf8(Path); \
            p.description         = QString::fromUtf8(Desc); \
            Permission::PermissionRegistry::instance().registerPoint(p); \
        } \
    }; \
    QES_CAT(QesAutoRegPermissionPoint_, suffix) QES_CAT(s_autoRegPermPoint_, suffix); \
    }

#define QES_REGISTER_PERMISSION_POINT(Key, Name, Type, ParentKey, Path, Desc) \
    QES_REGISTER_PERMISSION_POINT_IMPL(__LINE__, Key, Name, Type, ParentKey, Path, Desc)

#endif // QES_PERMISSION_REGISTRY_H
