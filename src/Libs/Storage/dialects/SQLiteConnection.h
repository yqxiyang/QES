#ifndef QES_STORAGE_SQLITECONNECTION_H
#define QES_STORAGE_SQLITECONNECTION_H

#include "SqlConnection.h"

namespace Storage {

/// SQLite 方言：Qt 全平台内置 QSQLITE 驱动，零外部依赖
class SQLiteConnection : public SqlConnection
{
public:
    QString driverName() const override { return SqlDriver::SQLite; }

protected:
    bool open(const DBConfig& config, const QString& connectionName) override;

    QString quoteIdentifier(const QString& id) const override;
    QString mapType(const QString& genericType, int length) const override;
    QString tableInfoSql(const QString& tableName) const override;
    QString limitOffsetClause(int limit, int offset) const override;
    qint64 lastInsertIdImpl() const override;
    QString autoIncrementClause() const override { return QStringLiteral("AUTOINCREMENT"); }
    int columnNameIndex() const override { return 1; }  // PRAGMA table_info 的第 2 列是 name
    QString buildTableExistsSql(const QString& tableName) const override;
    QString buildTablesSql() const override;
};

} // namespace Storage

#endif // QES_STORAGE_SQLITECONNECTION_H
