#ifndef QES_STORAGE_IQUERYRESULT_H
#define QES_STORAGE_IQUERYRESULT_H

#include <QVariant>
#include <QStringList>
#include <QSharedPointer>

namespace Storage {

/// 查询结果游标。实现方应保证结果集与底层连接的生命周期解耦。
class IQueryResult {
public:
    virtual ~IQueryResult() = default;

    virtual bool next() = 0;
    virtual QVariant value(const QString& name) const = 0;
    virtual QVariant value(int index) const = 0;
    virtual QVariant operator[](const QString& name) const = 0;
    virtual QStringList fieldNames() const = 0;
    virtual bool isSuccess() const = 0;
    virtual QString lastError() const = 0;
};

using SharedQueryResult = QSharedPointer<IQueryResult>;

} // namespace Storage

#endif // QES_STORAGE_IQUERYRESULT_H
