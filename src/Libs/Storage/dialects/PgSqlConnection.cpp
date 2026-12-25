#include "PgSqlConnection.h"
#include <QSqlError>
#include <QSqlQuery>

namespace Storage {

namespace {
QString escapeLiteral(const QString& s)
{
    QString out = s;
    out.replace('\'', QStringLiteral("''"));
    return out;
}
} // namespace

bool PgSqlConnection::open(const DBConfig& config, const QString& connectionName)
{
    if (!QSqlDatabase::isDriverAvailable(SqlDriver::PgSQL)) {
        setLastError(QStringLiteral("Qt 未安装 QPSQL 驱动"));
        return false;
    }
    m_connectionName = connectionName;
    m_db = QSqlDatabase::addDatabase(SqlDriver::PgSQL, m_connectionName);
    m_db.setHostName(config.host);
    if (config.port > 0) m_db.setPort(config.port);
    m_db.setDatabaseName(config.database);
    m_db.setUserName(config.username);
    m_db.setPassword(config.password);
    if (!config.options.isEmpty()) m_db.setConnectOptions(config.options);
    if (!m_db.open()) {
        setLastError(m_db.lastError().text());
        return false;
    }
    setLastError(QString());
    return true;
}

QString PgSqlConnection::quoteIdentifier(const QString& id) const
{
    QString escaped = id;
    escaped.replace('"', QStringLiteral("\"\""));
    return QStringLiteral("\"") + escaped + QStringLiteral("\"");
}

QString PgSqlConnection::mapType(const QString& genericType, int length) const
{
    const QString t = genericType.trimmed().toUpper();
    if (t == "INT" || t == "INTEGER") return QStringLiteral("INTEGER");
    if (t == "BIGINT") return QStringLiteral("BIGINT");
    if (t == "SMALLINT") return QStringLiteral("SMALLINT");
    if (t == "VARCHAR") return QStringLiteral("VARCHAR(%1)").arg(length > 0 ? length : 255);
    if (t == "CHAR") return QStringLiteral("CHAR(%1)").arg(length > 0 ? length : 1);
    if (t == "TEXT") return QStringLiteral("TEXT");
    if (t == "DATETIME") return QStringLiteral("TIMESTAMP");
    if (t == "DATE") return QStringLiteral("DATE");
    if (t == "TIME") return QStringLiteral("TIME");
    if (t == "DECIMAL" || t == "NUMERIC") return QStringLiteral("NUMERIC(18,4)");
    if (t == "FLOAT") return QStringLiteral("REAL");
    if (t == "DOUBLE" || t == "REAL") return QStringLiteral("DOUBLE PRECISION");
    if (t == "BOOL" || t == "BOOLEAN") return QStringLiteral("BOOLEAN");
    if (t == "BLOB") return QStringLiteral("BYTEA");
    return genericType;
}

QString PgSqlConnection::autoIncrementType(const QString& mappedType) const
{
    if (mappedType.compare(QStringLiteral("BIGINT"), Qt::CaseInsensitive) == 0)
        return QStringLiteral("BIGSERIAL");
    return QStringLiteral("SERIAL");
}

QString PgSqlConnection::tableInfoSql(const QString& tableName) const
{ return QStringLiteral("SELECT * FROM %1 WHERE 1=0").arg(quoteIdentifier(tableName)); }

QString PgSqlConnection::limitOffsetClause(int limit, int offset) const
{
    QString clause;
    if (limit > 0) clause = QStringLiteral("LIMIT %1").arg(limit);
    if (offset > 0) clause += (clause.isEmpty() ? QString() : QStringLiteral(" "))
                           + QStringLiteral("OFFSET %1").arg(offset);
    return clause;
}

qint64 PgSqlConnection::lastInsertIdImpl() const
{
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT lastval()")) && q.next())
        return q.value(0).toLongLong();
    return 0;
}

QString PgSqlConnection::buildTableExistsSql(const QString& tableName) const
{
    return QStringLiteral("SELECT 1 FROM information_schema.tables "
                          "WHERE table_schema = 'public' AND table_name = '%1'")
            .arg(escapeLiteral(tableName));
}

QString PgSqlConnection::buildTablesSql() const
{
    return QStringLiteral("SELECT tablename FROM pg_tables "
                         "WHERE schemaname = 'public' ORDER BY tablename");
}

} // namespace Storage
