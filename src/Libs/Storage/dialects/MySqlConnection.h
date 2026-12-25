#ifndef QES_STORAGE_MYSQLCONNECTION_H
#define QES_STORAGE_MYSQLCONNECTION_H

#include "SqlConnection.h"

namespace Storage {

/// MySQL/MariaDB 方言：需要 Qt 的 QMYSQL 驱动插件与 MySQL 客户端库
class MySqlConnection : public SqlConnection
{
public:
    QString driverName() const override { return SqlDriver::MySQL; }

protected:
    bool open(const DBConfig& config, const QString& connectionName) override;

    QString quoteIdentifier(const QString& id) const override;
    QString mapType(const QString& genericType, int length) const override;
    QString tableInfoSql(const QString& tableName) const override;
    QString limitOffsetClause(int limit, int offset) const override;
    qint64 lastInsertIdImpl() const override;
    QString autoIncrementClause() const override { return QStringLiteral("AUTO_INCREMENT"); }
    int columnNameIndex() const override { return 0; }  // SHOW COLUMNS 的第 1 列是 Field
    QString createTableSuffix() const override {
        return QStringLiteral("ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
    }
    QString buildTableExistsSql(const QString& tableName) const override;
    QString buildTablesSql() const override;
};

} // namespace Storage

#endif // QES_STORAGE_MYSQLCONNECTION_H
