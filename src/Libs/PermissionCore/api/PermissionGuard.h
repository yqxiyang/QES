#ifndef QES_PERMISSION_GUARD_H
#define QES_PERMISSION_GUARD_H

#include "PermissionCore_global.h"
#include "PermissionTypes.h"

#include <QObject>
#include <QString>

class QWidget;

// ======================================================================
// PermissionGuard — 权限点与控件的绑定 API
// ======================================================================
// 在创建控件的地方调用一次，等价于：
//   1. 把权限点声明注册进 PermissionRegistry（稳定 key + 展示元数据，仅内存）；
//   2. 给控件安装一个守卫子对象，监听登录/登出/角色与权限数据变化，
//      按 hasPermission(key) 自动 setVisible()。
//
// 典型用法（放在 addToolWidget 之后、控件创建位置，ParentKey 传插件名）：
//   QES_PERMISSION_BIND(btn, "settings.open", "设置",
//                       PermissionType::Button, "SettingsPlugin", "打开设置界面");
//
// 权限点按 parentKey 组成树：父节点即插件名，勾选父节点可全选该插件的权限点，
// 也可只勾选其中部分权限点；注册时若父节点不存在会自动补建同名 Group 节点。
// 注释掉这一行即同时取消权限声明与守卫，按钮恢复为所有人可见的普通控件。
// 仅当 Application 校验通过合法解锁串并进入 bypass 状态时控件才无条件显示；
// 权限核心未启动/初始化失败时按 fail-closed 隐藏。
// ======================================================================

namespace Permission {

/// 注册权限点并绑定控件显隐；返回守卫对象（父对象为 widget），失败返回 nullptr
PERMISSIONCORE_EXPORT QObject* bindWidgetPermission(
        QWidget* widget,
        const QString& key,
        const QString& displayName,
        PermissionType type = PermissionType::Button,
        const QString& parentKey = QString(),
        const QString& description = QString());

} // namespace Permission

/// 声明权限点并让 widget 随权限自动显示/隐藏
#define QES_PERMISSION_BIND(Widget, Key, Name, Type, ParentKey, Desc) \
    ::Permission::bindWidgetPermission((Widget), \
        QString::fromUtf8(Key), QString::fromUtf8(Name), (Type), \
        QString::fromUtf8(ParentKey), QString::fromUtf8(Desc))

#endif // QES_PERMISSION_GUARD_H
