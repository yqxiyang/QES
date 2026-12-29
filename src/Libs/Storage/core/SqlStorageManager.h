#ifndef QES_STORAGE_SQLSTORAGEMANAGER_H
#define QES_STORAGE_SQLSTORAGEMANAGER_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include "SqlConnection.h"
#include "IConnection.h"
#include <QMap>
#include <QReadWriteLock>

namespace Storage {

// ======================================================================
// SqlStorageManager — 单一 SQL 方言的连接管理者
// ======================================================================
// 不再有「文件 / 网络 / SQL」的通用存储接口：整个库只服务 SQL。
// 每个方言继承本类，实现 create()（造连接）与 checkExists()（库是否存在），
// 可选重写 initScripts() 提供建表脚本。连接按线程缓存（Qt SQL 连接不可跨线程）。
// ======================================================================
class STORAGE_EXPORT SqlStorageManager
        : public QEnableSharedFromThis<SqlStorageManager>
{
public:
    virtual ~SqlStorageManager();

    /// 配置并初始化；重复调用会先关闭旧连接再重建
    void configure(const DBConfig& config);
    DBConfig config() const;

    /// 对本线程返回一个可用连接（强类型）
    SharedSqlConnection sqlConnection();
    /// 对本线程返回一个可用连接（接口类型）
    SharedConnection getConnection();

    bool exists();
    void init();

    /// 释放本线程缓存的连接（线程退出前可显式调用）
    void releaseThreadConnection();
    /// 关闭并移除所有缓存连接
    void closeAll();

protected:
    virtual SharedSqlConnection create(const DBConfig& config) = 0;
    virtual bool checkExists(const DBConfig& config) = 0;
    virtual QStringList initScripts();

private:
    DBConfig m_config;
    QMap<Qt::HANDLE, SharedSqlConnection> m_connections;
    mutable QReadWriteLock m_mutex;
    bool m_initialized = false;
};

using SharedSqlStorageManager = QSharedPointer<SqlStorageManager>;

} // namespace Storage

#endif // QES_STORAGE_SQLSTORAGEMANAGER_H
