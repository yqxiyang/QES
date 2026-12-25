#include "SQLiteStorageManager.h"
#include "SQLiteConnection.h"
#include "SqlStorageFactory.h"
#include <QFile>

namespace Storage {

QES_REGISTER_SQL_DRIVER(SqlDriver::SQLite, SQLiteStorageManager)

SharedSqlConnection SQLiteStorageManager::create(const DBConfig& config)
{
    Q_UNUSED(config)
    return SharedSqlConnection(new SQLiteConnection());
}

bool SQLiteStorageManager::checkExists(const DBConfig& config)
{
    if (config.database.isEmpty() || config.database == QStringLiteral(":memory:"))
        return true;
    return QFile::exists(config.database);
}

} // namespace Storage
