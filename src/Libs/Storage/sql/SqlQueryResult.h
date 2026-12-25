#ifndef QES_STORAGE_SQLQUERYRESULT_H
#define QES_STORAGE_SQLQUERYRESULT_H

#include "IQueryResult.h"
#include <QSqlQuery>

namespace Storage {

// 内部实现头：不列入 INC_HEADERS，不导出符号。
// 外部只见 IQueryResult 接口；本类仅由 SqlConnection.cpp 在 DLL 内部构造。
/// 把 QSqlQuery 的结果集一次性快照到内存：
/// 游标不再依赖底层 QSqlDatabase，连接关闭/移除后仍可安全读取。
class SqlQueryResult : public IQueryResult {
public:
    explicit SqlQueryResult(const QSqlQuery& query);

    bool next() override;
    QVariant value(const QString& name) const override;
    QVariant value(int index) const override;
    QVariant operator[](const QString& name) const override;
    QStringList fieldNames() const override;
    bool isSuccess() const override;
    QString lastError() const override;

private:
    QStringList m_fieldNames;
    QList<QVariantList> m_rows;
    int m_index = -1;
    bool m_success = false;
    QString m_lastError;
};

} // namespace Storage

#endif // QES_STORAGE_SQLQUERYRESULT_H
