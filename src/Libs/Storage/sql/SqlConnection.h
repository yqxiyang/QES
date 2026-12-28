#ifndef QES_STORAGE_SQLCONNECTION_H
#define QES_STORAGE_SQLCONNECTION_H

#include "IConnection.h"
#include "IQueryResult.h"
#include "Storage_global.h"
#include <QMutex>
#include <QSqlDatabase>
#include <QSqlQuery>

namespace Storage {

// ======================================================================
// SqlConnection — 所有 SQL 方言的连接基类
// ======================================================================
// 「新增一种 SQL 方言」只需继承本类并实现方言纯虚函数：
//   open / close / driverName / quoteIdentifier / mapType / tableInfoSql /
//   limitOffsetClause / lastInsertIdImpl / buildTableExistsSql / buildTablesSql
// 可选重写：autoIncrementClause / createTableSuffix / buildXxxSql（SQL 语法差异较大时）
// 再配合 XxxStorageManager + QES_REGISTER_SQL_DRIVER 注册到工厂即可。
// ======================================================================
class STORAGE_EXPORT SqlConnection : public IConnection
{
public:
    friend class SqlStorageManager;
    SqlConnection();
    ~SqlConnection() override;

    // ---------- IConnection ----------
    bool isOpen() const final override;
    QString lastError() const final override;
    qint64 lastInsertId() const final override;
    bool insert(const InsertBuilder& builder) final override;
    bool update(const UpdateBuilder& builder) final override;
    bool remove(const DeleteBuilder& builder) final override;
    SharedQueryResult select(const QueryBuilder& builder) final override;

    // ---------- 原生 SQL / 事务 / DDL ----------
    bool exec(const QString& sql);
    bool exec(const QString& sql, const QVariantList& params);
    bool beginTransaction();
    bool commitTransaction();
    bool rollbackTransaction();

    bool createTable(const QString& tableName,
                     const QList<QMap<QString, QVariant>>& columns);
    bool dropTable(const QString& tableName);
    bool tableExists(const QString& tableName);
    QStringList tables();
    SharedQueryResult tableInfo(const QString& tableName);

    /// 表中现有的列名（供 ORM 表差异迁移比对，大小写按方言原样返回）
    QStringList existingColumns(const QString& tableName);
    /// 补一列：语法由方言的 buildAddColumnSql 决定
    bool addColumn(const QString& tableName, const QMap<QString, QVariant>& column);
    /// 表差异迁移：不存在则建表；已存在则为缺失的列逐个 addColumn
    /// 返回新增的列数；失败返回 -1（可查 lastError()）
    int migrateTable(const QString& tableName,
                     const QList<QMap<QString, QVariant>>& columns);

protected:
    // ---------- 连接生命周期（方言实现） ----------
    virtual bool open(const DBConfig& config, const QString& connectionName) = 0;
    /// 派生类析构后再由基类析构调用，故不能是纯虚；方言有特殊关闭逻辑可重写
    virtual void close();

    // ---------- 方言纯虚 ----------
    virtual QString quoteIdentifier(const QString& id) const = 0;
    virtual QString mapType(const QString& genericType, int length) const = 0;
    virtual QString tableInfoSql(const QString& tableName) const = 0;
    virtual QString limitOffsetClause(int limit, int offset) const = 0;
    virtual qint64 lastInsertIdImpl() const = 0;
    virtual QString buildTableExistsSql(const QString& tableName) const = 0;
    virtual QString buildTablesSql() const = 0;

    // ---------- 方言可选重写 ----------
    virtual QString autoIncrementClause() const { return QString(); }
    /// PostgreSQL 这类「自增体现在类型里」的方言可重写（如 INTEGER PRIMARY KEY -> SERIAL）
    virtual QString autoIncrementType(const QString& mappedType) const { return mappedType; }
    virtual QString createTableSuffix() const { return QString(); }
    /// tableInfo() 结果集中「列名」所在的列下标；负数表示直接取结果集字段名
    /// SQLite(PRAGMA) = 1，MySQL(SHOW COLUMNS) = 0，PgSQL(SELECT * WHERE 1=0) = -1
    virtual int columnNameIndex() const { return 0; }

    // ---------- SQL 构建虚函数（语法差异大时可整段重写） ----------
    virtual QString buildSelectSql(const QueryBuilder& builder, QVariantList& outParams) const;
    virtual QString buildInsertSql(const InsertBuilder& builder, QVariantList& outParams) const;
    virtual QString buildUpdateSql(const UpdateBuilder& builder, QVariantList& outParams) const;
    virtual QString buildDeleteSql(const DeleteBuilder& builder, QVariantList& outParams) const;
    virtual QString buildCreateTableSql(const QString& tableName,
                                       const QList<QMap<QString, QVariant>>& columns) const;
    virtual QString buildDropTableSql(const QString& tableName) const;
    /// 单列定义（CREATE TABLE 与 ALTER TABLE 共用），方言可整段重写
    virtual QString buildColumnDefinition(const QMap<QString, QVariant>& column) const;
    /// 已有表补列的 ALTER 语句；默认 ADD COLUMN，SQLite 限制下不带约束
    virtual QString buildAddColumnSql(const QString& tableName,
                                     const QMap<QString, QVariant>& column) const;

    /// 执行原生 SQL，返回 QSqlQuery（结果由 SqlQueryResult 快照，不长期持有连接）
    virtual QSqlQuery nativeSql(const QString& sql, const QVariantList& params = QVariantList());

    // ---------- 构建辅助 ----------
    QString quoteOrderBy(const QString& orderBy) const;

    template<typename ConditionType>
    QString buildWhereClause(const QList<ConditionType>& conditions,
                             QVariantList& outParams) const
    {
        if (conditions.isEmpty())
            return QString();

        QStringList parts;
        for (const auto& cond : conditions) {
            const QString op = cond.op.trimmed().toUpper();
            QString part;
            if (op == "IN") {
                if (cond.value.isEmpty()) {
                    part = "1 = 0";                 // 空集合 => 恒假，避免 "IN ()" 语法错误
                } else {
                    QStringList placeholders;
                    for (const QVariant& v : cond.value) {
                        placeholders << "?";
                        outParams << v;
                    }
                    part = quoteIdentifier(cond.field) + " IN (" + placeholders.join(", ") + ")";
                }
            } else if (op == "BETWEEN") {
                if (cond.value.size() >= 2) {
                    part = quoteIdentifier(cond.field) + " BETWEEN ? AND ?";
                    outParams << cond.value.at(0) << cond.value.at(1);
                } else if (cond.value.size() == 1) {
                    part = quoteIdentifier(cond.field) + " BETWEEN ? AND ?";
                    outParams << cond.value.at(0) << cond.value.at(0);
                } else {
                    part = "1 = 0";
                }
            } else if (op == "IS NULL" || op == "IS NOT NULL") {
                part = quoteIdentifier(cond.field) + " " + op;
            } else if (op == "=" || op == "!=" || op == "<>" || op == ">" ||
                       op == "<" || op == ">=" || op == "<=" || op == "LIKE") {
                if (cond.value.isEmpty()) {
                    part = "1 = 0";                 // 缺值不生成 "?"，防止绑定错位 / 越界
                } else {
                    part = quoteIdentifier(cond.field) + " " + op + " ?";
                    outParams << cond.value.at(0);
                }
            } else {
                if (cond.value.isEmpty()) {
                    part = "1 = 0";
                } else {
                    part = quoteIdentifier(cond.field) + " " + cond.op + " ?";
                    outParams << cond.value.at(0);
                }
            }

            if (!parts.isEmpty() && !cond.connector.isEmpty())
                part = cond.connector + " " + part;
            parts.append(part);
        }
        return parts.join(" ");
    }

    void setLastError(const QString& err);

    QSqlDatabase m_db;
    QString m_lastError;
    QString m_connectionName;
    mutable QMutex m_mutex;
};

using SharedSqlConnection = QSharedPointer<SqlConnection>;

} // namespace Storage

#endif // QES_STORAGE_SQLCONNECTION_H
