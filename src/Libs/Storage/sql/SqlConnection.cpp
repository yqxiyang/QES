#include "SqlConnection.h"
#include "SqlQueryResult.h"
#include <QSqlError>
#include <QMutexLocker>
#include <QSqlRecord>
#include <QThread>
#include <QDebug>
#include <QStringList>

namespace Storage {

SqlConnection::SqlConnection() = default;

SqlConnection::~SqlConnection()
{
    close();
    // 先释放本对象对 QSqlDatabase 的引用，再移除具名连接，
    // 否则 Qt 会打印 "connection 'xxx' is still in use" 警告。
    m_db = QSqlDatabase();
    if (!m_connectionName.isEmpty())
        QSqlDatabase::removeDatabase(m_connectionName);
}

void SqlConnection::close()
{
    if (m_db.isOpen())
        m_db.close();
}

bool SqlConnection::isOpen() const { return m_db.isOpen(); }

QString SqlConnection::lastError() const
{
    QMutexLocker locker(&m_mutex);
    return m_lastError;
}

void SqlConnection::setLastError(const QString& err)
{
    QMutexLocker locker(&m_mutex);
    m_lastError = err;
}

// ---------- 原生 SQL / 事务 ----------

bool SqlConnection::exec(const QString& sql)
{
    QSqlQuery query = nativeSql(sql);
    if (query.isActive() && !query.lastError().isValid())
        return true;
    setLastError(query.lastError().isValid()
                 ? query.lastError().text()
                 : QStringLiteral("SQL 执行失败（连接未打开或语句未激活）"));
    return false;
}

bool SqlConnection::exec(const QString& sql, const QVariantList& params)
{
    QSqlQuery query = nativeSql(sql, params);
    if (query.isActive() && !query.lastError().isValid())
        return true;
    setLastError(query.lastError().isValid()
                 ? query.lastError().text()
                 : QStringLiteral("SQL 执行失败（连接未打开或语句未激活）"));
    return false;
}

bool SqlConnection::beginTransaction()   { return m_db.transaction(); }
bool SqlConnection::commitTransaction()  { return m_db.commit(); }
bool SqlConnection::rollbackTransaction() { return m_db.rollback(); }

// ---------- DDL ----------

bool SqlConnection::createTable(const QString& tableName,
                                const QList<QMap<QString, QVariant>>& columns)
{ return exec(buildCreateTableSql(tableName, columns)); }

bool SqlConnection::dropTable(const QString& tableName)
{ return exec(buildDropTableSql(tableName)); }

bool SqlConnection::tableExists(const QString& tableName)
{
    QSqlQuery q = nativeSql(buildTableExistsSql(tableName));
    return q.next() && q.value(0).toBool();
}

QStringList SqlConnection::tables()
{
    QStringList result;
    QSqlQuery q = nativeSql(buildTablesSql());
    while (q.next())
        result.append(q.value(0).toString());
    return result;
}

SharedQueryResult SqlConnection::tableInfo(const QString& tableName)
{ return QSharedPointer<SqlQueryResult>::create(nativeSql(tableInfoSql(tableName))); }

QStringList SqlConnection::existingColumns(const QString& tableName)
{
    SharedQueryResult rs = tableInfo(tableName);
    if (!rs || !rs->isSuccess())
        return QStringList();
    const int idx = columnNameIndex();
    if (idx < 0)
        return rs->fieldNames();
    QStringList names;
    while (rs->next())
        names.append(rs->value(idx).toString());
    return names;
}

bool SqlConnection::addColumn(const QString& tableName,
                              const QMap<QString, QVariant>& column)
{ return exec(buildAddColumnSql(tableName, column)); }

int SqlConnection::migrateTable(const QString& tableName,
                                const QList<QMap<QString, QVariant>>& columns)
{
    if (!tableExists(tableName))
        return createTable(tableName, columns) ? columns.size() : -1;
    const QStringList existing = existingColumns(tableName);
    int added = 0;
    for (const auto& col : columns) {
        const QString name = col.value(QStringLiteral("name")).toString();
        if (name.isEmpty() || existing.contains(name, Qt::CaseInsensitive))
            continue;
        if (!addColumn(tableName, col))
            return -1;
        ++added;
    }
    return added;
}

qint64 SqlConnection::lastInsertId() const { return lastInsertIdImpl(); }

// ---------- 构建器操作 ----------

bool SqlConnection::insert(const InsertBuilder& builder)
{
    QVariantList params;
    QSqlQuery query = nativeSql(buildInsertSql(builder, params), params);
    if (query.lastError().isValid() || !query.isActive()) {
        setLastError(query.lastError().isValid() ? query.lastError().text()
                                                 : QStringLiteral("INSERT 未执行"));
        return false;
    }
    return true;
}

bool SqlConnection::update(const UpdateBuilder& builder)
{
    QVariantList params;
    QSqlQuery query = nativeSql(buildUpdateSql(builder, params), params);
    if (query.lastError().isValid() || !query.isActive()) {
        setLastError(query.lastError().isValid() ? query.lastError().text()
                                                 : QStringLiteral("UPDATE 未执行"));
        return false;
    }
    // 不再用 numRowsAffected() 判定成败：MySQL 等驱动对「值未变化」的 UPDATE 返回 0
    return true;
}

bool SqlConnection::remove(const DeleteBuilder& builder)
{
    QVariantList params;
    QSqlQuery query = nativeSql(buildDeleteSql(builder, params), params);
    if (query.lastError().isValid() || !query.isActive()) {
        setLastError(query.lastError().isValid() ? query.lastError().text()
                                                 : QStringLiteral("DELETE 未执行"));
        return false;
    }
    return true;
}

SharedQueryResult SqlConnection::select(const QueryBuilder& builder)
{
    QVariantList params;
    const QString sql = buildSelectSql(builder, params);
    return QSharedPointer<SqlQueryResult>::create(nativeSql(sql, params));
}

// ---------- 默认 SQL 构建（方言可重写） ----------

QString SqlConnection::quoteOrderBy(const QString& orderBy) const
{
    QStringList parts;
    const QStringList items = orderBy.split(',', Qt::SkipEmptyParts);
    for (QString item : items) {
        item = item.trimmed();
        QString direction;
        if (item.endsWith(QStringLiteral(" DESC"), Qt::CaseInsensitive)) {
            direction = QStringLiteral(" DESC");
            item.chop(5);
        } else if (item.endsWith(QStringLiteral(" ASC"), Qt::CaseInsensitive)) {
            direction = QStringLiteral(" ASC");
            item.chop(4);
        }
        parts << quoteIdentifier(item.trimmed()) + direction;
    }
    return parts.join(QStringLiteral(", "));
}

QString SqlConnection::buildSelectSql(const QueryBuilder& builder, QVariantList& outParams) const
{
    QStringList cols = builder.rawColumns();      // COUNT(*) 等表达式：不引用
    for (const QString& col : builder.columns())
        cols << quoteIdentifier(col);
    if (cols.isEmpty())
        cols << "*";

    QString sql = "SELECT " + cols.join(", ") + " FROM " + quoteIdentifier(builder.table());

    if (!builder.conditions().isEmpty()) {
        QVariantList whereParams;
        const QString where = buildWhereClause(builder.conditions(), whereParams);
        if (!where.isEmpty()) {
            sql += " WHERE " + where;
            outParams.append(whereParams);
        }
    }
    if (!builder.orderBy().isEmpty())
        sql += " ORDER BY " + quoteOrderBy(builder.orderBy());
    if (builder.limit() > 0 || builder.offset() > 0)
        sql += " " + limitOffsetClause(builder.limit(), builder.offset());
    return sql;
}

QString SqlConnection::buildInsertSql(const InsertBuilder& builder, QVariantList& outParams) const
{
    const auto data = builder.data();
    QStringList fields, placeholders;
    for (auto it = data.begin(); it != data.end(); ++it) {
        fields << quoteIdentifier(it.key());
        placeholders << "?";
        outParams << it.value();
    }
    if (fields.isEmpty())
        return QString();                          // 无字段交给 nativeSql 明确报错
    return QString("INSERT INTO %1 (%2) VALUES (%3)")
            .arg(quoteIdentifier(builder.table()), fields.join(", "), placeholders.join(", "));
}

QString SqlConnection::buildUpdateSql(const UpdateBuilder& builder, QVariantList& outParams) const
{
    const auto data = builder.data();
    QStringList setParts;
    for (auto it = data.begin(); it != data.end(); ++it) {
        setParts << quoteIdentifier(it.key()) + " = ?";
        outParams << it.value();
    }
    if (setParts.isEmpty())
        return QString();
    QString sql = QString("UPDATE %1 SET %2")
            .arg(quoteIdentifier(builder.table()), setParts.join(", "));
    if (!builder.conditions().isEmpty()) {
        QVariantList whereParams;
        const QString where = buildWhereClause(builder.conditions(), whereParams);
        if (!where.isEmpty()) {
            sql += " WHERE " + where;
            outParams.append(whereParams);
        }
    }
    return sql;
}

QString SqlConnection::buildDeleteSql(const DeleteBuilder& builder, QVariantList& outParams) const
{
    QString sql = "DELETE FROM " + quoteIdentifier(builder.table());
    if (!builder.conditions().isEmpty()) {
        QVariantList whereParams;
        const QString where = buildWhereClause(builder.conditions(), whereParams);
        if (!where.isEmpty()) {
            sql += " WHERE " + where;
            outParams.append(whereParams);
        }
    }
    return sql;
}

QString SqlConnection::buildColumnDefinition(const QMap<QString, QVariant>& col) const
{
    const QString name = col.value(QStringLiteral("name")).toString();
    const QString type = col.value(QStringLiteral("type")).toString();
    const int length = col.value(QStringLiteral("length")).toInt();
    const bool nullable = col.contains(QStringLiteral("nullable"))
            ? col.value(QStringLiteral("nullable")).toBool() : true;
    const bool primaryKey = col.value(QStringLiteral("primaryKey")).toBool();
    const bool autoInc = col.value(QStringLiteral("autoInc")).toBool();
    const bool unique = col.value(QStringLiteral("unique")).toBool();

    QString mapped = mapType(type, length);
    if (autoInc)
        mapped = autoIncrementType(mapped);
    QString def = quoteIdentifier(name) + " " + mapped;
    if (!nullable)
        def += " NOT NULL";
    if (unique)
        def += " UNIQUE";
    if (primaryKey)
        def += " PRIMARY KEY";
    if (autoInc) {
        const QString clause = autoIncrementClause();
        if (!clause.isEmpty())
            def += " " + clause;
    }
    return def;
}

QString SqlConnection::buildCreateTableSql(const QString& tableName,
                                           const QList<QMap<QString, QVariant>>& columns) const
{
    QStringList defs;
    for (const auto& col : columns)
        defs.append(buildColumnDefinition(col));
    QString sql = QString("CREATE TABLE IF NOT EXISTS %1 (%2)")
            .arg(quoteIdentifier(tableName), defs.join(", "));
    const QString suffix = createTableSuffix();
    if (!suffix.isEmpty())
        sql += " " + suffix;
    return sql;
}

QString SqlConnection::buildAddColumnSql(const QString& tableName,
                                        const QMap<QString, QVariant>& column) const
{
    // 给已有表补列时只带类型：SQLite 的 ADD COLUMN 不支持 PRIMARY KEY / UNIQUE，
    // 且已有数据会让 NOT NULL 无默认值的新列失败。约束由 createTable 路径负责。
    QMap<QString, QVariant> col = column;
    col.insert(QStringLiteral("nullable"), true);
    col.insert(QStringLiteral("primaryKey"), false);
    col.insert(QStringLiteral("autoInc"), false);
    col.insert(QStringLiteral("unique"), false);
    return QStringLiteral("ALTER TABLE %1 ADD COLUMN %2")
            .arg(quoteIdentifier(tableName), buildColumnDefinition(col));
}

QString SqlConnection::buildDropTableSql(const QString& tableName) const
{ return "DROP TABLE IF EXISTS " + quoteIdentifier(tableName); }

QSqlQuery SqlConnection::nativeSql(const QString& sql, const QVariantList& params)
{
    QSqlQuery query(m_db);
    if (!m_db.isOpen()) {
        setLastError(QStringLiteral("Database not open"));
        return query;
    }
    if (sql.isEmpty()) {
        setLastError(QStringLiteral("空 SQL 语句"));
        return query;
    }
    if (!params.isEmpty()) {
        if (!query.prepare(sql)) {
            setLastError(query.lastError().text());
            return query;
        }
        for (int i = 0; i < params.size(); ++i)
            query.bindValue(i, params[i]);
        query.exec();
    } else {
        query.exec(sql);
    }
    if (query.lastError().isValid())
        setLastError(query.lastError().text());
    return query;
}

} // namespace Storage
