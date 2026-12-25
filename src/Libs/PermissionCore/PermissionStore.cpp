#include "PermissionStore.h"
#include "PermissionRegistry.h"
#include "PermissionSchema.h"

#include "Orm.h"
#include "SqlConnection.h"
#include "SqlStorageFactory.h"
#include "TableMeta.h"
#include "Transaction.h"
#include <QDateTime>
#include <QCryptographicHash>
#include <QDebug>
#include <QStringList>
#include <QUuid>

namespace Permission {
namespace {

using Storage::SharedSqlConnection;

/// permission_settings 中保存解锁串密文的键
const char kBypassSettingKey[] = "permission_bypass_cipher";

QString isoNow()
{ return QDateTime::currentDateTime().toString(Qt::ISODate); }

/// 解锁串加解密：固定应用密钥派生的 SHA-256 流密钥做异或，再 Base64 编码。
/// 库里只存密文，配置文件中填明文；仅两者匹配时才允许跳过权限加载。
QByteArray xorKeystream(const QByteArray& data)
{
    static const QByteArray kKey("QES::PermissionCore::Bypass::v1");
    QByteArray out(data.size(), '\0');
    for (int offset = 0; offset < data.size(); offset += 32) {
        const QByteArray counter = QByteArray::number(offset / 32);
        const QByteArray block = QCryptographicHash::hash(kKey + '|' + counter,
                                                          QCryptographicHash::Sha256);
        for (int i = 0; i < block.size() && offset + i < data.size(); ++i)
            out[offset + i] = data.at(offset + i) ^ block.at(i);
    }
    return out;
}

QString encryptBypassToken(const QString& plain)
{ return QString::fromLatin1(xorKeystream(plain.toUtf8()).toBase64()); }

QString decryptBypassToken(const QString& cipher)
{ return QString::fromUtf8(xorKeystream(QByteArray::fromBase64(cipher.toUtf8()))); }

/// 生成 64 位十六进制随机解锁串（两个 UUID 拼接去横线）
QString randomBypassToken()
{
    QString token = QUuid::createUuid().toString(QUuid::WithoutBraces)
            + QUuid::createUuid().toString(QUuid::WithoutBraces);
    token.remove(QLatin1Char('-'));
    return token.toUpper();
}

/// sha256 十六进制摘要（64 位）视为已加密，避免从 users() 取回后二次 hash
bool isDigest(const QString& s)
{
    if (s.size() != 64) return false;
    for (QChar ch : s) {
        const ushort u = ch.unicode();
        const bool hex = (u >= '0' && u <= '9') || (u >= 'a' && u <= 'f')
                || (u >= 'A' && u <= 'F');
        if (!hex) return false;
    }
    return true;
}

QString normalizePassword(const QString& raw, const QString& userName)
{ return isDigest(raw) ? raw : hashPassword(raw, userName); }

QDateTime fromIso(const QString& s)
{ return QDateTime::fromString(s, Qt::ISODate); }

/// 拼上连接最近一次错误（ORM 写失败时 Connection 已记录 QSqlQuery 错误）
QString dbError(const QString& fallback)
{
    const SharedSqlConnection c = Storage::Orm::sqlConnection();
    const QString detail = c ? c->lastError() : QString();
    return detail.isEmpty() ? fallback : fallback + QStringLiteral(": ") + detail;
}

UserInfo toUserInfo(const UserRow& row)
{
    UserInfo u;
    u.userId       = quint32(row.user_id);
    u.userName     = row.user_name;
    u.displayName  = row.display_name;
    u.passwordHash = row.password_hash;
    u.enabled      = row.enabled;
    u.description  = row.description;
    u.createdAt    = fromIso(row.created_at);
    u.updatedAt    = fromIso(row.updated_at);
    return u;
}

RoleInfo toRoleInfo(const RoleRow& row)
{
    RoleInfo r;
    r.roleId      = quint32(row.role_id);
    r.roleName    = row.role_name;
    r.description = row.description;
    r.enabled     = row.enabled;
    r.createdAt   = fromIso(row.created_at);
    r.updatedAt   = fromIso(row.updated_at);
    return r;
}

/// 逐条删除查询出的实体行
template <typename Row>
bool removeRows(const QList<Row>& rows)
{
    for (Row r : rows) {
        if (!r.remove()) return false;
    }
    return true;
}

/// 整体替换某用户的角色关联（ORM：先查后逐条 remove，再逐条 insert）
bool replaceUserRoles(int userId, const QList<quint32>& roleIds)
{
    if (!removeRows(UserRoleRow::query().whereEqual("user_id", userId).find()))
        return false;
    for (quint32 rid : roleIds) {
        if (rid == 0) continue;
        const QList<UserRoleRow> exists = UserRoleRow::query()
                .whereEqual("user_id", userId)
                .whereEqual("role_id", int(rid)).find();
        if (!exists.isEmpty()) continue;
        UserRoleRow row;
        row.user_id = userId;
        row.role_id = int(rid);
        if (!row.insert()) return false;
    }
    return true;
}

/// 整体替换某角色的权限 key 授权（ORM：先查后逐条 remove，再逐条 insert）
bool replaceRolePermissions(int roleId, const QStringList& keys)
{
    if (!removeRows(RolePermissionRow::query().whereEqual("role_id", roleId).find()))
        return false;
    for (const QString& key : keys) {
        if (key.isEmpty()) continue;
        const QList<RolePermissionRow> exists = RolePermissionRow::query()
                .whereEqual("role_id", roleId)
                .whereEqual("permission_key", key).find();
        if (!exists.isEmpty()) continue;
        RolePermissionRow row;
        row.role_id = roleId;
        row.permission_key = key;
        if (!row.insert()) return false;
    }
    return true;
}

/// 用 ORM 的 Orm::migrate<T>() 建表/补列；失败时带回连接错误
template <typename Row>
bool migrateOne(QString* error)
{
    if (Storage::Orm::migrate<Row>() >= 0)
        return true;
    const SharedSqlConnection c = Storage::Orm::sqlConnection();
    *error = QStringLiteral("表迁移失败 %1: %2").arg(
                Storage::TableMeta<Row>::tableName(),
                c ? c->lastError() : QStringLiteral("无可用 SQL 连接"));
    return false;
}

} // namespace

PermissionStore& PermissionStore::instance()
{
    static PermissionStore s_store;
    return s_store;
}

void PermissionStore::setError(const QString& err)
{
    {
        QWriteLocker locker(&m_lock);
        m_lastError = err;
    }
    if (!err.isEmpty())
        qWarning() << "PermissionCore:" << err;
}

QString PermissionStore::lastError() const
{
    QReadLocker locker(&m_lock);
    return m_lastError;
}

bool PermissionStore::initialize()
{
    close();
    if (Storage::Orm::configuredDriver().isEmpty()) {
        setError(QStringLiteral("全局数据库未配置：请在 QESRuntime.json 的 database 节点配置数据库"));
        return false;
    }
    if (!migrateAll())
        return false;
    if (!ensureBuiltinAdmin())
        return false;
    // 首次启动（数据库不存在/无记录）时生成随机解锁串并加密写入；
    // 之后每次启动都校验配置里的串是否与库中密文匹配
    if (!ensureBypassToken())
        return false;
    reload();
    return true;
}

void PermissionStore::close()
{
    // 只清空内存快照：连接属于 Storage 的全局实例，不在这里关闭/释放
    QWriteLocker locker(&m_lock);
    m_users.clear();
    m_roles.clear();
    m_current = UserInfo();
    m_loggedIn = false;
    m_bypassCipher.clear();
    m_bypassPlain.clear();
    m_lastError.clear();
}

QString PermissionStore::databaseLabel() const
{
    const QString driver = Storage::Orm::configuredDriver();
    if (driver.isEmpty())
        return QString();
    Storage::SharedSqlStorageManager mgr =
            Storage::SqlStorageFactory::instance()->manager(driver);
    if (!mgr)
        return driver;
    const QString database = mgr->config().database;
    return database.isEmpty() ? driver : database;
}

bool PermissionStore::migrateAll()
{
    const SharedSqlConnection c = Storage::Orm::sqlConnection();
    if (c.isNull()) {
        setError(QStringLiteral("无可用 SQL 连接"));
        return false;
    }

    // 旧版模型：permission_points 表 + role_permissions(permission_point_id)。
    // 新模型按稳定 key 直接授权，旧授权是演示用的内置点/自增 id，无法平移，
    // 故重建空表并在下方给内置「管理员」角色补回超级权限。
    bool legacy = false;
    if (c->tableExists(QStringLiteral("role_permissions"))) {
        const QStringList cols = c->existingColumns(QStringLiteral("role_permissions"));
        if (cols.contains(QStringLiteral("permission_point_id"))
                && !cols.contains(QStringLiteral("permission_key"))) {
            if (!c->dropTable(QStringLiteral("role_permissions"))) {
                setError(QStringLiteral("迁移 role_permissions 失败: %1").arg(c->lastError()));
                return false;
            }
            legacy = true;
        }
    }
    if (legacy && c->tableExists(QStringLiteral("permission_points"))
            && !c->dropTable(QStringLiteral("permission_points"))) {
        setError(QStringLiteral("移除旧 permission_points 表失败: %1").arg(c->lastError()));
        return false;
    }

    QString error;
    const bool ok = migrateOne<UserRow>(&error)
            && migrateOne<RoleRow>(&error)
            && migrateOne<UserRoleRow>(&error)
            && migrateOne<RolePermissionRow>(&error)
            && migrateOne<SettingRow>(&error);
    if (!ok) {
        setError(error);
        return false;
    }

    if (legacy && !grantSuperToAdminRole())
        return false;
    return true;
}

bool PermissionStore::grantSuperToAdminRole()
{
    return transact([&]() -> bool {
        const QList<RoleRow> rows = RoleRow::query()
                .whereEqual("role_name", QStringLiteral("管理员")).find();
        for (const RoleRow& r : rows) {
            if (!r.enabled) continue;
            const QList<RolePermissionRow> exists = RolePermissionRow::query()
                    .whereEqual("role_id", r.role_id)
                    .whereEqual("permission_key", superPermissionKey()).find();
            if (!exists.isEmpty()) continue;
            RolePermissionRow row;
            row.role_id = r.role_id;
            row.permission_key = superPermissionKey();
            if (!row.insert()) {
                setError(dbError(QStringLiteral("补回管理员超级权限失败")));
                return false;
            }
        }
        return true;
    });
}

bool PermissionStore::ensureBuiltinAdmin()
{
    // 内置管理员账号与角色是系统最后一道准入保障：
    // 启动时强制自愈，避免历史库或异常写入把 "*" 删掉、把角色禁用或把 admin 踢出管理员角色。
    const QString adminUser = builtinAdminUserName();
    const QString adminRole = builtinAdminRoleName();
    const QString superKey  = superPermissionKey();
    const QString now       = isoNow();

    return transact([&]() -> bool {
        // 1. 内置管理员角色：有且仅有一个，启用且权限集合恒为 ["*"]
        QList<RoleRow> roles = RoleRow::query()
                .whereEqual("role_name", adminRole).find();
        int adminRoleId = 0;
        if (roles.isEmpty()) {
            RoleRow row;
            row.role_name   = adminRole;
            row.description = QStringLiteral("系统管理员，拥有所有权限");
            row.enabled     = true;
            row.created_at  = now;
            row.updated_at  = now;
            if (!row.insert()) {
                setError(dbError(QStringLiteral("恢复内置管理员角色失败")));
                return false;
            }
            adminRoleId = row.role_id;
            RolePermissionRow grant;
            grant.role_id = adminRoleId;
            grant.permission_key = superKey;
            if (!grant.insert()) {
                setError(dbError(QStringLiteral("恢复管理员超级权限失败")));
                return false;
            }
        } else {
            RoleRow keep = roles.takeFirst();
            adminRoleId = keep.role_id;
            for (const RoleRow& extra : roles) {
                if (!removeRows(UserRoleRow::query()
                                .whereEqual("role_id", extra.role_id).find())
                        || !removeRows(RolePermissionRow::query()
                                       .whereEqual("role_id", extra.role_id).find())) {
                    setError(dbError(QStringLiteral("清理重复管理员角色关联失败")));
                    return false;
                }
                RoleRow del;
                del.role_id = extra.role_id;
                if (!del.remove()) {
                    setError(dbError(QStringLiteral("清理重复管理员角色失败")));
                    return false;
                }
            }
            const QList<RolePermissionRow> grants = RolePermissionRow::query()
                    .whereEqual("role_id", adminRoleId).find();
            bool hasSuper = false;
            for (RolePermissionRow g : grants) {
                if (g.permission_key == superKey) {
                    hasSuper = true;
                    continue;
                }
                if (!g.remove()) {
                    setError(dbError(QStringLiteral("清理管理员角色多余权限失败")));
                    return false;
                }
            }
            if (!hasSuper) {
                RolePermissionRow row;
                row.role_id = adminRoleId;
                row.permission_key = superKey;
                if (!row.insert()) {
                    setError(dbError(QStringLiteral("恢复管理员超级权限失败")));
                    return false;
                }
            }
            if (!keep.enabled) {
                keep.enabled   = true;
                keep.updated_at = now;
                if (!keep.update()) {
                    setError(dbError(QStringLiteral("恢复管理员角色启用状态失败")));
                    return false;
                }
            }
        }

        // 2. 内置管理员账号：有且仅有一个，启用且绑定到管理员角色
        QList<UserRow> users = UserRow::query()
                .whereEqual("user_name", adminUser).find();
        int adminUserId = 0;
        if (users.isEmpty()) {
            UserRow row;
            row.user_name     = adminUser;
            row.display_name  = QStringLiteral("系统管理员");
            row.password_hash = hashPassword(QStringLiteral("123456"), adminUser);
            row.enabled       = true;
            row.description   = QStringLiteral("系统内置管理员账号");
            row.created_at    = now;
            row.updated_at    = now;
            if (!row.insert()) {
                setError(dbError(QStringLiteral("恢复内置管理员账号失败")));
                return false;
            }
            adminUserId = row.user_id;
            UserRoleRow link;
            link.user_id = adminUserId;
            link.role_id = adminRoleId;
            if (!link.insert()) {
                setError(dbError(QStringLiteral("恢复管理员账号角色绑定失败")));
                return false;
            }
        } else {
            UserRow keep = users.takeFirst();
            adminUserId = keep.user_id;
            for (const UserRow& extra : users) {
                if (!removeRows(UserRoleRow::query()
                                .whereEqual("user_id", extra.user_id).find())) {
                    setError(dbError(QStringLiteral("清理重复管理员账号关联失败")));
                    return false;
                }
                UserRow del;
                del.user_id = extra.user_id;
                if (!del.remove()) {
                    setError(dbError(QStringLiteral("清理重复管理员账号失败")));
                    return false;
                }
            }
            if (!keep.enabled) {
                keep.enabled    = true;
                keep.updated_at = now;
                if (!keep.update()) {
                    setError(dbError(QStringLiteral("恢复管理员账号启用状态失败")));
                    return false;
                }
            }
            const QList<UserRoleRow> links = UserRoleRow::query()
                    .whereEqual("user_id", adminUserId).find();
            bool hasAdminRole = false;
            for (UserRoleRow link : links) {
                if (link.role_id == adminRoleId) {
                    hasAdminRole = true;
                    continue;
                }
                if (!link.remove()) {
                    setError(dbError(QStringLiteral("清理管理员账号多余角色失败")));
                    return false;
                }
            }
            if (!hasAdminRole) {
                UserRoleRow row;
                row.user_id = adminUserId;
                row.role_id = adminRoleId;
                if (!row.insert()) {
                    setError(dbError(QStringLiteral("恢复管理员账号角色绑定失败")));
                    return false;
                }
            }
        }
        return true;
    });
}

bool PermissionStore::transact(const Body& body)
{
    if (Storage::Orm::sqlConnection().isNull()) {
        setError(QStringLiteral("无可用 SQL 连接"));
        return false;
    }
    Storage::Transaction tx(Storage::Orm::getConnection());
    if (!tx.begin()) {
        setError(QStringLiteral("开启事务失败: %1").arg(tx.lastError()));
        return false;
    }
    bool ok = false;
    try {
        ok = body();
    } catch (...) {
        tx.rollback();
        throw;
    }
    if (!ok) {
        tx.rollback();
        return false;
    }
    if (!tx.commit()) {
        setError(QStringLiteral("提交事务失败: %1").arg(tx.lastError()));
        return false;
    }
    return true;
}

bool PermissionStore::mutate(const Body& body, QString* error)
{
    // 写操作统一收口：事务成功才 reload 快照，失败把错误带出给调用方
    if (!transact(body)) {
        if (error) *error = lastError();
        return false;
    }
    reload();
    return true;
}

void PermissionStore::reload()
{
    // 通过 ORM 读出四张表的实体列表，全部读完后再一次性持写锁替换内存数据，
    // 读线程不会看到半更新的状态。
    QMap<quint32, UserInfo> users;
    QMap<quint32, RoleInfo> roles;

    const QList<UserRow> userRows = UserRow::all();
    for (const UserRow& row : userRows) {
        const UserInfo u = toUserInfo(row);
        if (u.isValid()) users.insert(u.userId, u);
    }
    const QList<RoleRow> roleRows = RoleRow::all();
    for (const RoleRow& row : roleRows) {
        const RoleInfo r = toRoleInfo(row);
        if (r.isValid()) roles.insert(r.roleId, r);
    }
    const QList<UserRoleRow> userRoleRows = UserRoleRow::all();
    for (const UserRoleRow& row : userRoleRows) {
        auto it = users.find(quint32(row.user_id));
        if (it != users.end())
            it->roleIds.append(quint32(row.role_id));
    }
    const QList<RolePermissionRow> grantRows = RolePermissionRow::all();
    for (const RolePermissionRow& row : grantRows) {
        auto it = roles.find(quint32(row.role_id));
        if (it != roles.end() && !row.permission_key.isEmpty())
            it->permissionKeys.append(row.permission_key);
    }

    // 防止同一角色出现重复 key（历史数据或异常写入时保持快照干净）
    for (auto it = roles.begin(); it != roles.end(); ++it)
        it->permissionKeys.removeDuplicates();

    QWriteLocker locker(&m_lock);
    m_users = users;
    m_roles = roles;
    // 登录用户若已被删除，顺带清掉登录态；仍存在则同步最新角色列表
    if (m_loggedIn) {
        auto it = users.constFind(m_current.userId);
        if (it == users.constEnd()) {
            m_current = UserInfo();
            m_loggedIn = false;
        } else {
            m_current = *it;
        }
    }
}

bool PermissionStore::seedIfEmpty()
{
    // 幂等补种：内置 admin 与「管理员」角色由 ensureBuiltinAdmin() 保证，
    // 这里只补齐默认「普通用户」角色与 test 账号；已存在的数据不覆盖，
    // 以免抹掉用户在权限管理里保存的授权与资料。
    const QString normalRole = QStringLiteral("普通用户");
    const QString testUser   = QStringLiteral("test");
    const QStringList normalPerms = QStringList()
            << QStringLiteral("personal.center")
            << QStringLiteral("settings.open")
            << QStringLiteral("theme.switch");

    const QString now = isoNow();
    const bool ok = transact([&]() -> bool {
        int normalRoleId = 0;
        const QList<RoleRow> existingRoles = RoleRow::query()
                .whereEqual("role_name", normalRole).find();
        if (existingRoles.isEmpty()) {
            RoleRow role;
            role.role_name   = normalRole;
            role.description = QStringLiteral("普通用户，可使用个人中心、设置与换肤");
            role.enabled     = true;
            role.created_at  = now;
            role.updated_at  = now;
            if (!role.insert()) {
                setError(dbError(QStringLiteral("播种普通用户角色失败")));
                return false;
            }
            normalRoleId = role.role_id;
            if (!replaceRolePermissions(normalRoleId, normalPerms)) {
                setError(dbError(QStringLiteral("播种普通用户权限失败")));
                return false;
            }
        } else {
            normalRoleId = existingRoles.first().role_id;
        }

        const QList<UserRow> existingUsers = UserRow::query()
                .whereEqual("user_name", testUser).find();
        if (existingUsers.isEmpty()) {
            UserRow user;
            user.user_name     = testUser;
            user.display_name  = QStringLiteral("测试用户");
            user.password_hash = hashPassword(QStringLiteral("123456"), testUser);
            user.enabled       = true;
            user.description   = QStringLiteral("测试账号");
            user.created_at    = now;
            user.updated_at    = now;
            if (!user.insert()) {
                setError(dbError(QStringLiteral("播种测试用户失败")));
                return false;
            }
            if (normalRoleId) {
                UserRoleRow link;
                link.user_id = user.user_id;
                link.role_id = normalRoleId;
                if (!link.insert()) {
                    setError(dbError(QStringLiteral("播种测试用户角色失败")));
                    return false;
                }
            }
        }
        return true;
    });
    if (!ok)
        return false;
    reload();
    return true;
}

// ---------------------------------------------------------------- 权限加载开关

bool PermissionStore::ensureBypassToken()
{
    const QString key = QString::fromUtf8(kBypassSettingKey);
    const QList<SettingRow> rows = SettingRow::query().whereEqual("setting_key", key).find();
    if (!rows.isEmpty() && !rows.first().setting_value.trimmed().isEmpty()) {
        const QString cipher = rows.first().setting_value;
        QWriteLocker locker(&m_lock);
        m_bypassCipher = cipher;
        m_bypassPlain  = decryptBypassToken(cipher);
        return true;
    }

    const QString plain  = randomBypassToken();
    const QString cipher = encryptBypassToken(plain);
    const bool ok = transact([&]() -> bool {
        const QList<SettingRow> again = SettingRow::query()
                .whereEqual("setting_key", key).find();
        if (again.isEmpty()) {
            SettingRow row;
            row.setting_key   = key;
            row.setting_value = cipher;
            row.updated_at    = isoNow();
            if (!row.insert()) {
                setError(dbError(QStringLiteral("写入权限解锁串失败")));
                return false;
            }
        } else {
            SettingRow row = again.first();
            row.setting_value = cipher;
            row.updated_at    = isoNow();
            if (!row.update()) {
                setError(dbError(QStringLiteral("写入权限解锁串失败")));
                return false;
            }
        }
        return true;
    });
    if (!ok)
        return false;
    {
        QWriteLocker locker(&m_lock);
        m_bypassCipher = cipher;
        m_bypassPlain  = plain;
    }
    // 首次生成时输出一次明文，供管理员写入 QESRuntime.json 的 permissionBypassToken
    qWarning() << "PermissionCore: 首次初始化已生成权限解锁串（数据库仅保存密文）:"
               << plain;
    return true;
}

bool PermissionStore::verifyBypassToken(const QString& plainToken) const
{
    const QString candidate = plainToken.trimmed();
    if (candidate.isEmpty())
        return false;
    QReadLocker locker(&m_lock);
    if (m_bypassCipher.isEmpty())
        return false;
    return m_bypassCipher == encryptBypassToken(candidate);
}

bool PermissionStore::isCurrentUserAdmin() const
{
    QReadLocker locker(&m_lock);
    if (!m_loggedIn)
        return false;
    if (m_current.userName == builtinAdminUserName())
        return true;
    const QString superKey = superPermissionKey();
    for (quint32 rid : m_current.roleIds) {
        auto it = m_roles.constFind(rid);
        if (it == m_roles.constEnd() || !it->enabled)
            continue;
        if (it->permissionKeys.contains(superKey))
            return true;
    }
    return false;
}

QString PermissionStore::currentBypassToken() const
{
    if (!isCurrentUserAdmin())
        return QString();
    QReadLocker locker(&m_lock);
    return m_bypassPlain;
}

bool PermissionStore::rotateBypassToken(QString* outToken, QString* error)
{
    if (!isCurrentUserAdmin()) {
        if (error) *error = QStringLiteral("仅管理员可以设置权限加载开关");
        return false;
    }
    const QString key    = QString::fromUtf8(kBypassSettingKey);
    const QString plain  = randomBypassToken();
    const QString cipher = encryptBypassToken(plain);
    const bool ok = transact([&]() -> bool {
        const QList<SettingRow> rows = SettingRow::query()
                .whereEqual("setting_key", key).find();
        if (rows.isEmpty()) {
            SettingRow row;
            row.setting_key   = key;
            row.setting_value = cipher;
            row.updated_at    = isoNow();
            if (!row.insert()) {
                setError(dbError(QStringLiteral("保存权限解锁串失败")));
                return false;
            }
        } else {
            SettingRow row = rows.first();
            row.setting_value = cipher;
            row.updated_at    = isoNow();
            if (!row.update()) {
                setError(dbError(QStringLiteral("保存权限解锁串失败")));
                return false;
            }
        }
        return true;
    });
    if (!ok) {
        if (error) *error = lastError();
        return false;
    }
    {
        QWriteLocker locker(&m_lock);
        m_bypassCipher = cipher;
        m_bypassPlain  = plain;
    }
    if (outToken) *outToken = plain;
    return true;
}

bool PermissionStore::revokeBypassToken(QString* error)
{
    if (!isCurrentUserAdmin()) {
        if (error) *error = QStringLiteral("仅管理员可以设置权限加载开关");
        return false;
    }
    const QString key = QString::fromUtf8(kBypassSettingKey);
    const bool ok = transact([&]() -> bool {
        const QList<SettingRow> rows = SettingRow::query()
                .whereEqual("setting_key", key).find();
        for (SettingRow row : rows) {
            if (!row.remove()) {
                setError(dbError(QStringLiteral("吊销权限解锁串失败")));
                return false;
            }
        }
        return true;
    });
    if (!ok) {
        if (error) *error = lastError();
        return false;
    }
    QWriteLocker locker(&m_lock);
    m_bypassCipher.clear();
    m_bypassPlain.clear();
    return true;
}

// ---------------------------------------------------------------- 只读快照

QList<UserInfo> PermissionStore::users() const
{ QReadLocker locker(&m_lock); return m_users.values(); }

QList<RoleInfo> PermissionStore::roles() const
{ QReadLocker locker(&m_lock); return m_roles.values(); }

UserInfo PermissionStore::userByName(const QString& userName) const
{
    QReadLocker locker(&m_lock);
    for (const UserInfo& u : m_users)
        if (u.userName == userName) return u;
    return UserInfo();
}

UserInfo PermissionStore::currentUser() const
{ QReadLocker locker(&m_lock); return m_current; }

bool PermissionStore::isLoggedIn() const
{ QReadLocker locker(&m_lock); return m_loggedIn; }

PermissionResult PermissionStore::checkUnlocked(const QString& permissionKey) const
{
    // 权限点必须存在于代码注册表；角色里残留的旧 key 视为未注册 -> NotExist
    if (!PermissionRegistry::instance().has(permissionKey))
        return PermissionResult::NotExist;
    if (!m_loggedIn)
        return PermissionResult::Denied;

    // 父节点授权继承：命中权限点自身、任一祖先（插件名）或 "*" 即允许
    const QString superKey = superPermissionKey();
    QStringList candidates = PermissionRegistry::instance().ancestorKeys(permissionKey);
    candidates.append(permissionKey);
    for (quint32 rid : m_current.roleIds) {
        auto it = m_roles.constFind(rid);
        if (it == m_roles.constEnd() || !it->enabled)
            continue;
        if (it->permissionKeys.contains(superKey))
            return PermissionResult::Allowed;
        for (const QString& candidate : candidates) {
            if (it->permissionKeys.contains(candidate))
                return PermissionResult::Allowed;
        }
    }
    return PermissionResult::Denied;
}

PermissionResult PermissionStore::checkPermission(const QString& permissionKey) const
{
    QReadLocker locker(&m_lock);
    return checkUnlocked(permissionKey);
}

// ---------------------------------------------------------------- 登录

bool PermissionStore::login(const QString& userName, const QString& password,
                            UserInfo* out, QString* error)
{
    const UserInfo found = userByName(userName);
    const QString deny = QStringLiteral("用户名或密码错误");
    if (!found.isValid()) { if (error) *error = deny; return false; }
    if (!found.enabled)   { if (error) *error = QStringLiteral("账号已禁用"); return false; }
    // 兼容旧库里遗留的明文密码；新建库由 seedIfEmpty 写入摘要
    if (found.passwordHash != hashPassword(password, userName)
            && found.passwordHash != password) {
        if (error) *error = deny;
        return false;
    }
    {
        QWriteLocker locker(&m_lock);
        m_current  = found;
        m_loggedIn = true;
    }
    if (out) *out = found;
    return true;
}

void PermissionStore::logout()
{
    // 只清空登录态，不动快照数据
    QWriteLocker locker(&m_lock);
    m_current  = UserInfo();
    m_loggedIn = false;
}

// ---------------------------------------------------------------- 用户 / 角色写操作

bool PermissionStore::addUser(const UserInfo& user, QString* error)
{
    if (user.userName.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("用户名不能为空");
        return false;
    }
    if (user.userName.trimmed() == builtinAdminUserName()) {
        if (error) *error = QStringLiteral("内置管理员账号不可重复创建");
        return false;
    }
    if (userByName(user.userName).isValid()) {
        if (error) *error = QStringLiteral("用户名已存在");
        return false;
    }
    const QString now = isoNow();
    return mutate([&]() -> bool {
        UserRow row;
        row.user_name     = user.userName;
        row.display_name  = user.displayName;
        row.password_hash = normalizePassword(user.passwordHash, user.userName);
        row.enabled       = user.enabled;
        row.description   = user.description;
        row.created_at    = now;
        row.updated_at    = now;
        if (!row.insert()) {
            setError(dbError(QStringLiteral("新增用户失败")));
            return false;
        }
        if (!replaceUserRoles(row.user_id, user.roleIds)) {
            setError(dbError(QStringLiteral("新增用户角色失败")));
            return false;
        }
        return true;
    }, error);
}

bool PermissionStore::updateUser(const UserInfo& user, QString* error)
{
    if (!user.isValid()) {
        if (error) *error = QStringLiteral("用户 id 无效");
        return false;
    }
    UserRow row = UserRow::find(user.userId);
    if (row.user_id == 0) {
        if (error) *error = QStringLiteral("用户不存在");
        return false;
    }
    QList<quint32> roleIds = user.roleIds;
    const bool isAdminUser = (row.user_name == builtinAdminUserName()
                              || user.userName.trimmed() == builtinAdminUserName());
    if (isAdminUser) {
        // 显示名/描述/密码允许修改（个人中心），但账号名、启用状态与管理员角色绑定受保护
        if (user.userName.trimmed() != builtinAdminUserName()) {
            if (error) *error = QStringLiteral("内置管理员账号不可改名");
            return false;
        }
        if (!user.enabled) {
            if (error) *error = QStringLiteral("内置管理员账号不可禁用");
            return false;
        }
        const QList<RoleRow> adminRoles = RoleRow::query()
                .whereEqual("role_name", builtinAdminRoleName()).find();
        if (!adminRoles.isEmpty()) {
            roleIds.clear();
            roleIds.append(quint32(adminRoles.first().role_id));
        }
    }
    return mutate([&]() -> bool {
        // 实体 update() 会写回全部非主键列：created_at 保留读出的原值，
        // password_hash 空表示不修改密码
        row.user_name    = user.userName;
        row.display_name = user.displayName;
        row.enabled      = user.enabled;
        row.description  = user.description;
        row.updated_at   = isoNow();
        if (!user.passwordHash.isEmpty())
            row.password_hash = normalizePassword(user.passwordHash, user.userName);
        if (!row.update()) {
            setError(dbError(QStringLiteral("更新用户失败")));
            return false;
        }
        if (!replaceUserRoles(row.user_id, roleIds)) {
            setError(dbError(QStringLiteral("更新用户角色失败")));
            return false;
        }
        return true;
    }, error);
}

bool PermissionStore::removeUser(quint32 userId, QString* error)
{
    const UserRow row = UserRow::find(int(userId));
    if (row.user_name == builtinAdminUserName()) {
        if (error) *error = QStringLiteral("内置管理员账号不可删除");
        return false;
    }
    return mutate([&]() -> bool {
        if (!replaceUserRoles(int(userId), QList<quint32>())) {
            setError(dbError(QStringLiteral("删除用户角色失败")));
            return false;
        }
        UserRow row;
        row.user_id = int(userId);
        if (!row.remove()) {
            setError(dbError(QStringLiteral("删除用户失败")));
            return false;
        }
        return true;
    }, error);
}

bool PermissionStore::addRole(const RoleInfo& role, QString* error)
{
    if (role.roleName.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("角色名不能为空");
        return false;
    }
    if (role.roleName.trimmed() == builtinAdminRoleName()) {
        if (error) *error = QStringLiteral("内置管理员角色不可重复创建");
        return false;
    }
    const QString now = isoNow();
    return mutate([&]() -> bool {
        RoleRow row;
        row.role_name   = role.roleName;
        row.description = role.description;
        row.enabled     = role.enabled;
        row.created_at  = now;
        row.updated_at  = now;
        if (!row.insert()) {
            setError(dbError(QStringLiteral("新增角色失败")));
            return false;
        }
        if (!replaceRolePermissions(row.role_id, role.permissionKeys)) {
            setError(dbError(QStringLiteral("新增角色权限失败")));
            return false;
        }
        return true;
    }, error);
}

bool PermissionStore::updateRole(const RoleInfo& role, QString* error)
{
    if (!role.isValid()) {
        if (error) *error = QStringLiteral("角色 id 无效");
        return false;
    }
    if (role.roleName.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("角色名不能为空");
        return false;
    }
    RoleRow row = RoleRow::find(role.roleId);
    if (row.role_id == 0) {
        if (error) *error = QStringLiteral("角色不存在");
        return false;
    }
    if (row.role_name == builtinAdminRoleName()
            || role.roleName.trimmed() == builtinAdminRoleName()) {
        if (error) *error = QStringLiteral("内置管理员角色的超级权限 * 受保护，不可修改");
        return false;
    }
    return mutate([&]() -> bool {
        // created_at 保留读出的原值，只刷新业务字段与 updated_at
        row.role_name   = role.roleName;
        row.description = role.description;
        row.enabled     = role.enabled;
        row.updated_at  = isoNow();
        if (!row.update()) {
            setError(dbError(QStringLiteral("更新角色失败")));
            return false;
        }
        if (!replaceRolePermissions(row.role_id, role.permissionKeys)) {
            setError(dbError(QStringLiteral("更新角色权限失败")));
            return false;
        }
        return true;
    }, error);
}

bool PermissionStore::removeRole(quint32 roleId, QString* error)
{
    const RoleRow row = RoleRow::find(int(roleId));
    if (row.role_name == builtinAdminRoleName()) {
        if (error) *error = QStringLiteral("内置管理员角色不可删除");
        return false;
    }
    return mutate([&]() -> bool {
        if (!replaceRolePermissions(int(roleId), QStringList())) {
            setError(dbError(QStringLiteral("删除角色权限失败")));
            return false;
        }
        if (!removeRows(UserRoleRow::query().whereEqual("role_id", int(roleId)).find())) {
            setError(dbError(QStringLiteral("删除角色用户关联失败")));
            return false;
        }
        RoleRow row;
        row.role_id = int(roleId);
        if (!row.remove()) {
            setError(dbError(QStringLiteral("删除角色失败")));
            return false;
        }
        return true;
    }, error);
}

} // namespace Permission
