#ifndef QES_STORAGE_ICONNECTION_H
#define QES_STORAGE_ICONNECTION_H

#include <QSharedPointer>
#include "IQueryResult.h"
#include "SqlConfig.h"
#include "InsertBuilder.h"
#include "QueryBuilder.h"
#include "DeleteBuilder.h"
#include "UpdateBuilder.h"

namespace Storage {

/// SQL 连接接口：以查询构建器为输入，屏蔽各数据库方言差异。
/// 具体方言由 SqlConnection 的子类实现。
class IConnection : public QEnableSharedFromThis<IConnection>
{
public:
    IConnection() = default;
    virtual ~IConnection() = default;

    virtual bool isOpen() const = 0;
    virtual QString lastError() const = 0;
    virtual qint64 lastInsertId() const { return 0; }
    /// 当前连接所属的 Qt 驱动名（如 "QSQLITE"）
    virtual QString driverName() const = 0;

    template<typename T>
    QSharedPointer<T> as() {
        return qSharedPointerCast<T>(sharedFromThis());
    }

    virtual bool insert(const InsertBuilder& builder) = 0;
    virtual bool update(const UpdateBuilder& builder) = 0;
    virtual bool remove(const DeleteBuilder& builder) = 0;
    virtual SharedQueryResult select(const QueryBuilder& builder) = 0;
};

using SharedConnection = QSharedPointer<IConnection>;

} // namespace Storage

#endif // QES_STORAGE_ICONNECTION_H
