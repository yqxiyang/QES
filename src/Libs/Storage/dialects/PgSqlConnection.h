#ifndef QES_STORAGE_PGSQLCONNECTION_H
#define QES_STORAGE_PGSQLCONNECTION_H

#include "SqlConnection.h"

namespace Storage {

/// PostgreSQL 方言：Qt 自带 QPSQL 驱动，需服务端可达
class PgSqlConnection : public SqlConnection
{
public:
    QString driverName() const override { return SqlDriver::PgSQL; }

protected:
    bool open(const DBConfig& config, const QString& connectionName) override;

    QString quoteIdentifier(const QString& id) const override;
    QString mapType(const QString& genericType, int length) const override;
    QString tableInfoSql(const QString& tableName) const override;
    QString limitOffsetClause(int limit, int offset) const override;
    qint64 lastInsertIdImpl() const override;
    QString autoIncrementType(const QString& mappedType) const override;
    int columnNameIndex() const override { return -1; }  // SELECT * WHERE 1=0：取结果集字段名
    QString buildTableExistsSql(const QString& tableName) const override;
    QString buildTablesSql() const override;
};

} // namespace Storage

#endif // QES_STORAGE_PGSQLCONNECTION_H
