#include "PermissionTypes.h"

#include <QCryptographicHash>
#include <QVariantList>

namespace Permission {

QString hashPassword(const QString& plain, const QString& salt)
{
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData((salt + QStringLiteral(":") + plain).toUtf8());
    return QString::fromLatin1(h.result().toHex());
}

QVariantMap userInfoToMap(const UserInfo& u)
{
    QVariantMap m;
    m.insert(QStringLiteral("userId"),       u.userId);
    m.insert(QStringLiteral("userName"),     u.userName);
    m.insert(QStringLiteral("displayName"),  u.displayName);
    m.insert(QStringLiteral("passwordHash"), u.passwordHash);
    m.insert(QStringLiteral("enabled"),      u.enabled);
    m.insert(QStringLiteral("description"),  u.description);
    m.insert(QStringLiteral("createdAt"),    u.createdAt.toString(Qt::ISODate));
    m.insert(QStringLiteral("updatedAt"),    u.updatedAt.toString(Qt::ISODate));
    QVariantList roles;
    for (quint32 id : u.roleIds) roles.append(id);
    m.insert(QStringLiteral("roleIds"), roles);
    return m;
}

UserInfo userInfoFromMap(const QVariantMap& m)
{
    UserInfo u;
    u.userId       = m.value(QStringLiteral("userId")).toUInt();
    u.userName     = m.value(QStringLiteral("userName")).toString();
    u.displayName  = m.value(QStringLiteral("displayName")).toString();
    u.passwordHash = m.value(QStringLiteral("passwordHash")).toString();
    u.enabled      = m.contains(QStringLiteral("enabled"))
            ? m.value(QStringLiteral("enabled")).toBool() : true;
    u.description  = m.value(QStringLiteral("description")).toString();
    u.createdAt    = QDateTime::fromString(
                m.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
    u.updatedAt    = QDateTime::fromString(
                m.value(QStringLiteral("updatedAt")).toString(), Qt::ISODate);
    for (const QVariant& v : m.value(QStringLiteral("roleIds")).toList())
        u.roleIds.append(v.toUInt());
    return u;
}

QVariantMap roleInfoToMap(const RoleInfo& r)
{
    QVariantMap m;
    m.insert(QStringLiteral("roleId"),      r.roleId);
    m.insert(QStringLiteral("roleName"),    r.roleName);
    m.insert(QStringLiteral("description"), r.description);
    m.insert(QStringLiteral("enabled"),     r.enabled);
    m.insert(QStringLiteral("createdAt"),   r.createdAt.toString(Qt::ISODate));
    m.insert(QStringLiteral("updatedAt"),   r.updatedAt.toString(Qt::ISODate));
    QVariantList perms;
    for (const QString& key : r.permissionKeys) perms.append(key);
    m.insert(QStringLiteral("permissionKeys"), perms);
    return m;
}

RoleInfo roleInfoFromMap(const QVariantMap& m)
{
    RoleInfo r;
    r.roleId      = m.value(QStringLiteral("roleId")).toUInt();
    r.roleName    = m.value(QStringLiteral("roleName")).toString();
    r.description = m.value(QStringLiteral("description")).toString();
    r.enabled     = m.contains(QStringLiteral("enabled"))
            ? m.value(QStringLiteral("enabled")).toBool() : true;
    r.createdAt   = QDateTime::fromString(
                m.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
    r.updatedAt   = QDateTime::fromString(
                m.value(QStringLiteral("updatedAt")).toString(), Qt::ISODate);
    for (const QVariant& v : m.value(QStringLiteral("permissionKeys")).toList())
        r.permissionKeys.append(v.toString());
    return r;
}

QString permissionTypeName(PermissionType t)
{
    switch (t) {
    case PermissionType::Button:    return QStringLiteral("Button");
    case PermissionType::Menu:      return QStringLiteral("Menu");
    case PermissionType::Page:      return QStringLiteral("Page");
    case PermissionType::Operation: return QStringLiteral("Operation");
    case PermissionType::Group:     return QStringLiteral("Group");
    }
    return QStringLiteral("Operation");
}

} // namespace Permission
