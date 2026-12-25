#ifndef QES_STORAGE_SQLCONFIG_H
#define QES_STORAGE_SQLCONFIG_H

#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantList>

namespace Storage {

// ====== Qt SQL 驱动名（QSqlDatabase::addDatabase 的 type） ======
// 与 QSqlDatabase::drivers() 返回值一致，大小写敏感。
namespace SqlDriver {
constexpr const char* SQLite = "QSQLITE";
constexpr const char* MySQL  = "QMYSQL";
constexpr const char* PgSQL  = "QPSQL";
} // namespace SqlDriver

/// 默认方言：SQLite（Qt 全平台内置驱动，零外部依赖）
constexpr const char* QES_SQL_DEFAULT_DRIVER = SqlDriver::SQLite;

// ====== 连接配置 ======
// 只描述「一个 SQL 数据库」所需的参数；driver 决定用哪套方言与 Qt 驱动。
// SQLite   : database 为文件路径或 ":memory:"，其余字段忽略
// MySQL/PG: host / port / database / username / password / options 生效
struct DBConfig
{
    QString driver   = QES_SQL_DEFAULT_DRIVER;
    QString host;
    int      port    = 0;
    QString  database = QStringLiteral(":memory:");
    QString  username;
    QString  password;
    QString  options;
};

// ====== WHERE 条件描述（供四个 Builder 与方言构建器共用） ======
struct Condition {
    QString      field;       // 字段名（原始，未引用）
    QString      op;          // 操作符：= != > < >= <= LIKE IN BETWEEN IS NULL IS NOT NULL
    QVariantList value;       // 参数值（0 / 1 / 2 / N 个）
    QString      connector;    // "AND" / "OR"，仅用于第 2 个及之后的条件
};

} // namespace Storage

#endif // QES_STORAGE_SQLCONFIG_H
