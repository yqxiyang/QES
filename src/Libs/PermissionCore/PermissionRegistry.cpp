#include "PermissionRegistry.h"

namespace Permission {

PermissionRegistry& PermissionRegistry::instance()
{
    static PermissionRegistry s_registry;
    return s_registry;
}

bool PermissionRegistry::registerPoint(const PermissionPoint& point)
{
    const QString key = point.permissionKey.trimmed();
    if (key.isEmpty())
        return false;

    QWriteLocker locker(&m_lock);
    const PermissionPoint previous = m_points.value(key);
    PermissionPoint p = point;
    p.permissionKey = key;
    p.parentKey     = point.parentKey.trimmed();
    if (p.permissionPointName.trimmed().isEmpty())
        p.permissionPointName = key;
    m_points.insert(key, p);
    // 显式注册的同名节点不再视为自动补建分组
    m_autoGroups.remove(key);

    // 子节点注册时若父节点不存在：按插件名自动补建 Group 父节点
    if (!p.parentKey.isEmpty() && !m_points.contains(p.parentKey)) {
        PermissionPoint group;
        group.permissionKey       = p.parentKey;
        group.permissionPointName = p.parentKey;
        group.permissionType      = PermissionType::Group;
        group.description         = QStringLiteral("插件权限分组，勾选即授权该插件全部权限点");
        m_points.insert(p.parentKey, group);
        m_autoGroups.insert(p.parentKey);
    }

    // 若改写了父级，回收旧自动分组（在无子节点引用时）
    if (!previous.parentKey.isEmpty()
            && previous.parentKey != p.parentKey
            && m_autoGroups.contains(previous.parentKey)) {
        bool used = false;
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it) {
            if (it.value().parentKey == previous.parentKey) {
                used = true;
                break;
            }
        }
        if (!used) {
            m_points.remove(previous.parentKey);
            m_autoGroups.remove(previous.parentKey);
        }
    }
    return true;
}

bool PermissionRegistry::unregisterPoint(const QString& key)
{
    QWriteLocker locker(&m_lock);
    const PermissionPoint removed = m_points.value(key);
    if (!m_points.contains(key))
        return false;
    m_points.remove(key);
    m_autoGroups.remove(key);

    // 自动补建的父分组在最后一个子节点撤销后一并消失
    if (!removed.parentKey.isEmpty() && m_autoGroups.contains(removed.parentKey)) {
        bool used = false;
        for (auto it = m_points.constBegin(); it != m_points.constEnd(); ++it) {
            if (it.value().parentKey == removed.parentKey) {
                used = true;
                break;
            }
        }
        if (!used) {
            m_points.remove(removed.parentKey);
            m_autoGroups.remove(removed.parentKey);
        }
    }
    return true;
}

PermissionPoint PermissionRegistry::point(const QString& key) const
{
    QReadLocker locker(&m_lock);
    return m_points.value(key);
}

QList<PermissionPoint> PermissionRegistry::points() const
{
    QReadLocker locker(&m_lock);
    return m_points.values();
}

bool PermissionRegistry::has(const QString& key) const
{
    QReadLocker locker(&m_lock);
    return m_points.contains(key);
}

QStringList PermissionRegistry::ancestorKeys(const QString& key) const
{
    QReadLocker locker(&m_lock);
    QStringList ancestors;
    QSet<QString> visited;
    visited.insert(key);
    QString parent = m_points.value(key).parentKey;
    while (!parent.isEmpty() && !visited.contains(parent)) {
        ancestors.append(parent);
        visited.insert(parent);
        parent = m_points.value(parent).parentKey;
    }
    return ancestors;
}

} // namespace Permission
