#ifndef QES_STORAGE_SQLSTORAGEFACTORY_H
#define QES_STORAGE_SQLSTORAGEFACTORY_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include "SqlStorageManager.h"
#include <QMap>
#include <QReadWriteLock>
#include <functional>

namespace Storage {

// ======================================================================
// SqlStorageFactory — 按 Qt 驱动名注册 / 缓存 SQL 方言
// ======================================================================
// 扩展点：新方言在 dialects/ 下实现 XxxConnection + XxxStorageManager，
// 然后一行 QES_REGISTER_SQL_DRIVER("QXXX", XxxStorageManager) 即可。
// ======================================================================
class STORAGE_EXPORT SqlStorageFactory
{
public:
    using Constructor = std::function<SharedSqlStorageManager()>;

    static SqlStorageFactory* instance();

    /// 取（或创建并缓存）某个方言的 manager；类型安全版本
    QSharedPointer<SqlStorageManager> manager(const QString& driver = QES_SQL_DEFAULT_DRIVER) const;
    template<typename T>
    QSharedPointer<T> manager(const QString& driver = QES_SQL_DEFAULT_DRIVER) const {
        return manager(driver).dynamicCast<T>();
    }

    /// 创建一个「不进工厂缓存」的独立 manager，由调用方持有。
    /// 用途：进程里需要多个互不干扰的数据库（例如不同插件各管一份 db），
    /// 各自 configure() 不会像共用缓存 manager 那样互相覆盖 DBConfig/closeAll。
    /// Orm::configure() 仍走 manager() 的进程级实例，两者隔离。
    QSharedPointer<SqlStorageManager> createManager(
            const QString& driver = QES_SQL_DEFAULT_DRIVER) const;

    void registerDriver(Constructor&& ctor, const QString& driver);
    template<typename T>
    void registerDriver(const QString& driver) {
        registerDriver([]() -> SharedSqlStorageManager {
            return QSharedPointer<T>::create();
        }, driver);
    }

    /// 已注册的方言名
    QStringList registeredDrivers() const;
    /// 当前 Qt 是否真的装了该驱动（QSqlDatabase::drivers()），
    /// 例如 Qt 5.14.2 MSVC 预编译包没有 QMYSQL 插件时返回 false
    bool isDriverAvailable(const QString& driver) const;

private:
    SqlStorageFactory() = default;
    mutable QMap<QString, Constructor> m_ctors;
    mutable QMap<QString, SharedSqlStorageManager> m_managers;
    mutable QReadWriteLock m_mutex;
};

/// 方言自动注册宏：放在 XxxStorageManager.cpp 的命名空间内即可。
/// 注册器放在匿名 namespace 内以获得「内部链接」：若用外部链接的具名类型，
/// 多个 cpp 行号/__COUNTER__ 相同时会生成同名类型，链接期 COMDAT 折叠会吞掉
/// 其中几个方言的注册（表现为部分方言「未注册」）。
#define QES_REGISTER_SQL_DRIVER_IMPL(suffix, driverName, ManagerClass) \
    namespace { \
    struct QES_CAT(AutoRegisterSqlDriver_, suffix) { \
        QES_CAT(AutoRegisterSqlDriver_, suffix)() { \
            Storage::SqlStorageFactory::instance()->registerDriver<ManagerClass>(driverName); \
        } \
    }; \
    QES_CAT(AutoRegisterSqlDriver_, suffix) QES_CAT(s_autoRegisterSqlDriver_, suffix); \
    }

#define QES_REGISTER_SQL_DRIVER(driverName, ManagerClass) \
    QES_REGISTER_SQL_DRIVER_IMPL(__LINE__, driverName, ManagerClass)

#define QES_CAT_IMPL(a, b) a##b
#define QES_CAT(a, b) QES_CAT_IMPL(a, b)

} // namespace Storage

#endif // QES_STORAGE_SQLSTORAGEFACTORY_H
