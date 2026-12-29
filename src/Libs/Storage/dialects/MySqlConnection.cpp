#include "MySqlConnection.h"
#include <QSqlError>
#include <QSqlQuery>

namespace Storage {

namespace {
QString escapeLiteral(const QString& s)
{
    QString out = s;
    out.replace('\'', QStringLiteral("''"));
    out.replace('\\', QStringLiteral("\\\\"));
    return out;
}
} // namespace

bool MySqlConnection::open(const DBConfig& config, const QString& connectionName)
{
    if (!QSqlDatabase::isDriverAvailable(SqlDriver::MySQL)) {
        setLastError(QStringLiteral("Qt 未安装 QMYSQL 驱动（可用驱动: %1）；"
                                    "需编译 Qt 的 sqldrivers/mysql 插件并部署 libmysql.dll")
                     .arg(QSqlDatabase::drivers().join(QStringLiteral(", "))));
        return false;
    }
    m_connectionName = connectionName;
    m_db = QSqlDatabase::addDatabase(SqlDriver::MySQL, m_connectionName);
    m_db.setHostName(config.host);
    if (config.port > 0)
        m_db.setPort(config.port);
    m_db.setDatabaseName(config.database);
    m_db.setUserName(config.username);
    m_db.setPassword(config.password);
    if (!config.options.isEmpty())
        m_db.setConnectOptions(config.options);
    if (!m_db.open()) {
        setLastError(m_db.lastError().text());
        return false;
    }
    exec(QStringLiteral("SET NAMES utf8mb4"));
    setLastError(QString());
    return true;
}

QString MySqlConnection::quoteIdentifier(const QString& id) const
{
    QString escaped = id;
    escaped.replace('`', QStringLiteral("``"));
    return QStringLiteral("`") + escaped + QStringLiteral("`");
}

QString MySqlConnection::mapType(const QString& genericType, int length) const
{
    const QString t = genericType.trimmed().toUpper();
    if (t == "INT" || t == "INTEGER") return QStringLiteral("INT");
    if (t == "BIGINT") return QStringLiteral("BIGINT");
    if (t == "SMALLINT") return QStringLiteral("SMALLINT");
    if (t == "TINYINT") return QStringLiteral("TINYINT");
    if (t == "VARCHAR") return QStringLiteral("VARCHAR(%1)").arg(length > 0 ? length : 255);
    if (t == "CHAR") return QStringLiteral("CHAR(%1)").arg(length > 0 ? length : 1);
    if (t == "TEXT" || t == "LONGTEXT") return t;
    if (t == "DATETIME") return QStringLiteral("DATETIME");
    if (t == "DATE") return QStringLiteral("DATE");
    if (t == "TIME") return QStringLiteral("TIME");
    if (t == "DECIMAL" || t == "NUMERIC") return QStringLiteral("DECIMAL(18,4)");
    if (t == "FLOAT") return QStringLiteral("FLOAT");
    if (t == "DOUBLE" || t == "REAL") return QStringLiteral("DOUBLE");
    if (t == "BOOL" || t == "BOOLEAN") return QStringLiteral("TINYINT(1)");
    if (t == "BLOB") return QStringLiteral("BLOB");
    return genericType;
}

QString MySqlConnection::tableInfoSql(const QString& tableName) const
{ return QStringLiteral("SHOW COLUMNS FROM %1").arg(quoteIdentifier(tableName)); }

QString MySqlConnection::limitOffsetClause(int limit, int offset) const
{
    if (limit <= 0 && offset <= 0)
        return QString();
    // MySQL 的 OFFSET 必须跟在 LIMIT 后；只给 offset 时用一个极大 LIMIT
    const qint64 n = limit > 0 ? limit : 18446744073709551615ULL;
    QString clause = QStringLiteral("LIMIT %1").arg(n);
    if (offset > 0)
        clause += QStringLiteral(" OFFSET %1").arg(offset);
    return clause;
}

qint64 MySqlConnection::lastInsertIdImpl() const
{
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT LAST_INSERT_ID()")) && q.next())
        return q.value(0).toLongLong();
    return 0;
}

QString MySqlConnection::buildTableExistsSql(const QString& tableName) const
{
    return QStringLiteral("SELECT 1 FROM information_schema.TABLES "
                          "WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = '%1'")
            .arg(escapeLiteral(tableName));
}

QString MySqlConnection::buildTablesSql() const
{
    return QStringLiteral("SELECT TABLE_NAME FROM information_schema.TABLES "
                          "WHERE TABLE_SCHEMA = DATABASE() AND TABLE_TYPE = 'BASE TABLE' "
                          "ORDER BY TABLE_NAME");
}

} // namespace Storage
