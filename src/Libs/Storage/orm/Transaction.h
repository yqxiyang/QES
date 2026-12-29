#ifndef QES_STORAGE_ORM_TRANSACTION_H
#define QES_STORAGE_ORM_TRANSACTION_H

#include "SqlConnection.h"
#include "IConnection.h"
#include <QString>

namespace Storage {

// ======================================================================
// Transaction — ORM 事务的 RAII 封装（纯头实现，无需导出符号）
// ======================================================================
// 连接由 Orm::getConnection() 取（按线程缓存），事务绑定在该连接上。
// 析构时若仍处于活动状态则自动回滚，避免异常路径泄漏未提交事务。
// 常规用法用 Orm::transaction(F&&)，需要手动控制边界时才直接用本类。
// ======================================================================
class Transaction
{
public:
    Transaction() = default;

    explicit Transaction(const SharedConnection& conn)
        : m_conn(conn ? conn->as<SqlConnection>() : SharedSqlConnection()) {}

    ~Transaction() {
        if (m_conn && m_active)
            m_conn->rollbackTransaction();
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    bool begin() {
        if (!m_conn || m_active)
            return false;
        m_active = m_conn->beginTransaction();
        return m_active;
    }

    bool commit() {
        if (!m_active)
            return false;
        m_active = false;
        return m_conn->commitTransaction();
    }

    bool rollback() {
        if (!m_active)
            return false;
        m_active = false;
        return m_conn->rollbackTransaction();
    }

    bool isActive() const { return m_active; }
    bool isValid()  const { return !m_conn.isNull(); }
    QString lastError() const
    { return m_conn ? m_conn->lastError() : QStringLiteral("Transaction: 无可用 SQL 连接"); }

private:
    SharedSqlConnection m_conn;
    bool m_active = false;
};

} // namespace Storage

#endif // QES_STORAGE_ORM_TRANSACTION_H
