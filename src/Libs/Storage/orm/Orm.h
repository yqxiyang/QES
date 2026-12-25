#ifndef QES_STORAGE_ORM_H
#define QES_STORAGE_ORM_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include "SqlStorageFactory.h"
#include "SqlStorageManager.h"
#include "SqlConnection.h"
#include "IConnection.h"
#include "TableMeta.h"
#include "Transaction.h"
#include <QString>
#include <QDebug>

namespace Storage {

// ======================================================================
// Orm — 全局配置入口（整个库只服务 SQL）
// ======================================================================
// App 启动时调用一次 configure()，后续所有 ORM 操作自动按配置的 SQL 方言取连接。
// 切换方言：configure(config, SqlDriver::MySQL) 即可，无需改动实体代码。
class STORAGE_EXPORT Orm {
public:
    Orm() = delete;

    /// 一次性配置（必须在任何 ORM 操作前调用）
    static bool configure(const DBConfig& config
                          )
    {
        auto mgr = SqlStorageFactory::instance()->manager(config.driver);
        if (!mgr) {
            qCritical() << "Orm::configure — 无法获取 SQL 方言:" << config.driver;
            return false;
        }
        if (!SqlStorageFactory::instance()->isDriverAvailable(config.driver)) {
            qWarning() << "Orm::configure — Qt 未安装该驱动，连接将在打开时失败:" << config.driver;
        }
        DBConfig cfg = config;
        mgr->configure(cfg);
        s_configuredDriver = config.driver;
        return true;
    }

    /// 内部用：Repository / Query 自动获取连接
    static SharedConnection getConnection(const QString& driver = QString())
    {
        const QString d = driver.isEmpty() ? s_configuredDriver : driver;
        if (d.isEmpty()) {
            qCritical() << "Orm::getConnection — 未配置 ORM，请先调用 Orm::configure()";
            return nullptr;
        }
        auto mgr = SqlStorageFactory::instance()->manager(d);
        return mgr ? mgr->getConnection() : nullptr;
    }

    static QString configuredDriver() { return s_configuredDriver; }

    /// 内部/高级用：取当前配置方言的强类型连接（可调用 DDL 与事务）
    static SharedSqlConnection sqlConnection() {
        SharedConnection c = getConnection();
        return c ? c->as<SqlConnection>() : SharedSqlConnection();
    }

    // ==================================================================
    // 由 TableTraits<T> 驱动的 DDL：实体不再需要手写列描述
    // ==================================================================
    template<typename T>
    static bool createTable() {
        const QString err = TableMeta<T>::validate();
        if (!err.isEmpty()) {
            qCritical() << "Orm::createTable — 映射非法:" << err;
            return false;
        }
        SharedSqlConnection conn = sqlConnection();
        if (!conn) {
            qCritical() << "Orm::createTable — 未配置 ORM，请先调用 Orm::configure()";
            return false;
        }
        return conn->createTable(TableMeta<T>::tableName(), TableMeta<T>::createColumns());
    }

    template<typename T>
    static bool dropTable() {
        SharedSqlConnection conn = sqlConnection();
        return conn ? conn->dropTable(TableMeta<T>::tableName()) : false;
    }

    template<typename T>
    static bool tableExists() {
        SharedSqlConnection conn = sqlConnection();
        return conn ? conn->tableExists(TableMeta<T>::tableName()) : false;
    }

    /// 表差异迁移：不存在则建表，已存在则为缺失列补列。
    /// 返回新增列数；-1 表示失败（可查连接 lastError()）
    template<typename T>
    static int migrate() {
        const QString err = TableMeta<T>::validate();
        if (!err.isEmpty()) {
            qCritical() << "Orm::migrate — 映射非法:" << err;
            return -1;
        }
        SharedSqlConnection conn = sqlConnection();
        if (!conn) {
            qCritical() << "Orm::migrate — 未配置 ORM，请先调用 Orm::configure()";
            return -1;
        }
        return conn->migrateTable(TableMeta<T>::tableName(), TableMeta<T>::createColumns());
    }

    /// 事务便捷入口：回调返回 true 提交，返回 false 或抛异常则回滚。
    /// 回调签名须为 bool()（或可隐式转 bool 的返回值）。
    template<typename F>
    static bool transaction(F&& fn) {
        Transaction tx(getConnection());
        if (!tx.begin()) {
            qWarning() << "Orm::transaction — 开启事务失败:" << tx.lastError();
            return false;
        }
        bool ok = false;
        try {
            ok = fn();
        } catch (...) {
            tx.rollback();
            throw;
        }
        if (ok)
            return tx.commit();
        tx.rollback();
        return false;
    }

private:
    static QString s_configuredDriver;
};

} // namespace Storage

#endif // QES_STORAGE_ORM_H
