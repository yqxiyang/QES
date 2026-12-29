#include "SqlStorageFactory.h"
#include <QSqlDatabase>
#include <QDebug>

namespace Storage {

SqlStorageFactory* SqlStorageFactory::instance()
{
    static SqlStorageFactory s_factory;
    return &s_factory;
}

QSharedPointer<SqlStorageManager> SqlStorageFactory::manager(const QString& driver) const
{
    {
        QReadLocker locker(&m_mutex);
        auto it = m_managers.constFind(driver);
        if (it != m_managers.constEnd() && it.value())
            return it.value();
    }

    Constructor ctor;
    {
        QReadLocker locker(&m_mutex);
        auto it = m_ctors.constFind(driver);
        if (it == m_ctors.constEnd()) {
            qCritical() << "SqlStorageFactory — 未注册的 SQL 方言:" << driver;
            return nullptr;
        }
        ctor = it.value();
    }

    SharedSqlStorageManager mgr = ctor();
    if (!mgr) {
        qWarning() << "SqlStorageFactory — 方言构造返回空:" << driver;
        return nullptr;
    }
    {
        QWriteLocker locker(&m_mutex);
        m_managers[driver] = mgr;
    }
    return mgr;
}

QSharedPointer<SqlStorageManager> SqlStorageFactory::createManager(const QString& driver) const
{
    Constructor ctor;
    {
        QReadLocker locker(&m_mutex);
        auto it = m_ctors.constFind(driver);
        if (it == m_ctors.constEnd()) {
            qCritical() << "SqlStorageFactory — 未注册的 SQL 方言:" << driver;
            return nullptr;
        }
        ctor = it.value();
    }
    return ctor ? ctor() : QSharedPointer<SqlStorageManager>();
}

void SqlStorageFactory::registerDriver(Constructor&& ctor, const QString& driver)
{
    QWriteLocker locker(&m_mutex);
    m_ctors[driver] = std::move(ctor);
    m_managers.remove(driver);       // 覆盖注册时丢掉旧实例，避免拿到过期的 manager
}

QStringList SqlStorageFactory::registeredDrivers() const
{
    QReadLocker locker(&m_mutex);
    return m_ctors.keys();
}

bool SqlStorageFactory::isDriverAvailable(const QString& driver) const
{
    return QSqlDatabase::isDriverAvailable(driver);
}

} // namespace Storage
