#include "SqlStorageManager.h"
#include <QThread>
#include <QAtomicInt>
#include <QDebug>

namespace Storage {

SqlStorageManager::~SqlStorageManager() { closeAll(); }

void SqlStorageManager::configure(const DBConfig& config)
{
    closeAll();
    m_config = config;
    m_initialized = false;
    init();
}

DBConfig SqlStorageManager::config() const
{
    QReadLocker locker(&m_mutex);
    return m_config;
}

bool SqlStorageManager::exists() { return checkExists(m_config); }

void SqlStorageManager::init()
{
    SharedSqlConnection conn = sqlConnection();
    if (!conn) {
        qCritical() << "SqlStorageManager::init — 无法获取连接";
        m_initialized = false;
        return;
    }
    m_initialized = true;
    const QStringList scripts = initScripts();
    for (const QString& sql : scripts) {
        if (!conn->exec(sql))
            qCritical() << "Init script failed:" << conn->lastError() << "SQL:" << sql;
    }
}

SharedConnection SqlStorageManager::getConnection() { return sqlConnection(); }

SharedSqlConnection SqlStorageManager::sqlConnection()
{
    const Qt::HANDLE tid = QThread::currentThreadId();
    {
        QReadLocker locker(&m_mutex);
        auto it = m_connections.constFind(tid);
        if (it != m_connections.constEnd() && it.value() && it.value()->isOpen())
            return it.value();
    }

    SharedSqlConnection conn = create(m_config);
    if (!conn) {
        qWarning() << "SqlStorageManager::sqlConnection — create() 返回空";
        return nullptr;
    }
    if (!conn->isOpen()) {
        // 名字必须全局唯一：同一线程上重新 configure / closeAll 后再建连接时，
        // 若沿用同名会让 QSqlDatabase::addDatabase 移除仍在被外部引用的旧连接
        static QAtomicInt s_seq;
        const QString name = QStringLiteral("qes_sql_%1_%2_%3")
                .arg(m_config.driver)
                .arg(quintptr(tid))
                .arg(s_seq.fetchAndAddRelaxed(1) + 1);
        if (!conn->open(m_config, name)) {
            qCritical() << "SqlStorageManager::sqlConnection — 连接打开失败:" << conn->lastError();
            return nullptr;
        }
    }

    QWriteLocker locker(&m_mutex);
    m_connections.insert(tid, conn);
    return conn;
}

void SqlStorageManager::releaseThreadConnection()
{
    const Qt::HANDLE tid = QThread::currentThreadId();
    QWriteLocker locker(&m_mutex);
    m_connections.remove(tid);
}

void SqlStorageManager::closeAll()
{
    QMap<Qt::HANDLE, SharedSqlConnection> old;
    {
        QWriteLocker locker(&m_mutex);
        old.swap(m_connections);
    }
    // old 在作用域结束时析构，SqlConnection 析构会关闭并移除具名 Qt SQL 连接
    m_initialized = false;
}

QStringList SqlStorageManager::initScripts() { return QStringList(); }

} // namespace Storage
