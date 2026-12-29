#include "SQLiteConnection.h"
#include <QSqlError>
#include <QSqlQuery>

namespace Storage {

bool SQLiteConnection::open(const DBConfig& config, const QString& connectionName)
{
    if (!QSqlDatabase::isDriverAvailable(SqlDriver::SQLite)) {
        setLastError(QStringLiteral("Qt 未安装 QSQLITE 驱动"));
        return false;
    }
    const QString dbFile = config.database.isEmpty()
                         ? QStringLiteral(":memory:") : config.database;
    m_connectionName = connectionName;
    m_db = QSqlDatabase::addDatabase(SqlDriver::SQLite, m_connectionName);
    m_db.setDatabaseName(dbFile);
    if (!config.options.isEmpty())
        m_db.setConnectOptions(config.options);
    if (!m_db.open()) {
        setLastError(m_db.lastError().text());
        return false;
    }
    // SQLite 外键约束默认关闭，显式打开
    exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    setLastError(QString());
    return true;
}

QString SQLiteConnection::quoteIdentifier(const QString& id) const
{
    QString escaped = id;
    escaped.replace('"', QStringLiteral("\"\""));
    return QStringLiteral("\"") + escaped + QStringLiteral("\"");
}

QString SQLiteConnection::mapType(const QString& genericType, int length) const
{
    Q_UNUSED(length)
    const QString t = genericType.trimmed().toUpper();
    if (t == "INT" || t == "INTEGER" || t == "BIGINT" || t == "SMALLINT") return "INTEGER";
    if (t == "VARCHAR" || t == "CHAR" || t == "TEXT" || t == "DATETIME" || t == "DATE") return "TEXT";
    if (t == "DECIMAL" || t == "FLOAT" || t == "DOUBLE" || t == "REAL") return "REAL";
    if (t == "BOOL" || t == "BOOLEAN") return "INTEGER";
    if (t == "BLOB") return "BLOB";
    return genericType;
}

QString SQLiteConnection::tableInfoSql(const QString& tableName) const
{ return QStringLiteral("PRAGMA table_info(%1)").arg(quoteIdentifier(tableName)); }

QString SQLiteConnection::limitOffsetClause(int limit, int offset) const
{
    // 只设置 offset 时 SQLite 需要 LIMIT -1 OFFSET n
    if (limit <= 0 && offset <= 0)
        return QString();
    QString clause = QStringLiteral("LIMIT %1").arg(limit > 0 ? limit : -1);
    if (offset > 0)
        clause += QStringLiteral(" OFFSET %1").arg(offset);
    return clause;
}

qint64 SQLiteConnection::lastInsertIdImpl() const
{
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT last_insert_rowid()")) && q.next())
        return q.value(0).toLongLong();
    return 0;
}

QString SQLiteConnection::buildTableExistsSql(const QString& tableName) const
{
    QString escaped = tableName;
    escaped.replace('\'', QStringLiteral("''"));
    return QStringLiteral("SELECT 1 FROM sqlite_master WHERE type='table' AND name='%1'").arg(escaped);
}

QString SQLiteConnection::buildTablesSql() const
{ return QStringLiteral("SELECT name FROM sqlite_master WHERE type='table' ORDER BY name"); }

} // namespace Storage
