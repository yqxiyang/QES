#include "PgSqlStorageManager.h"
#include "PgSqlConnection.h"
#include "SqlStorageFactory.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QThread>

namespace Storage {

QES_REGISTER_SQL_DRIVER(SqlDriver::PgSQL, PgSqlStorageManager)

SharedSqlConnection PgSqlStorageManager::create(const DBConfig& config)
{
    Q_UNUSED(config)
    return SharedSqlConnection(new PgSqlConnection());
}

bool PgSqlStorageManager::checkExists(const DBConfig& config)
{
    if (!QSqlDatabase::isDriverAvailable(SqlDriver::PgSQL))
        return false;
    const QString probe = QStringLiteral("qes_pgsql_probe_%1")
            .arg(quintptr(QThread::currentThreadId()));
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(SqlDriver::PgSQL, probe);
        db.setHostName(config.host);
        if (config.port > 0) db.setPort(config.port);
        db.setDatabaseName(config.database);
        db.setUserName(config.username);
        db.setPassword(config.password);
        if (!config.options.isEmpty()) db.setConnectOptions(config.options);
        QSqlQuery q(db);
        ok = db.open() && q.exec(QStringLiteral("SELECT 1"));
    }
    QSqlDatabase::removeDatabase(probe);
    return ok;
}

} // namespace Storage
