#include "SqlQueryResult.h"
#include <QSqlError>
#include <QSqlRecord>

namespace Storage {

SqlQueryResult::SqlQueryResult(const QSqlQuery& query)
{
    m_success = query.isActive() && !query.lastError().isValid();
    if (!m_success) {
        m_lastError = query.lastError().isValid()
                    ? query.lastError().text()
                    : QStringLiteral("查询未执行或连接未打开");
        return;
    }

    const QSqlRecord rec = query.record();
    for (int i = 0; i < rec.count(); ++i)
        m_fieldNames.append(rec.fieldName(i));

    // 一次性把结果集读进内存，之后不再依赖底层 QSqlDatabase
    QSqlQuery q(query);
    while (q.next()) {
        QVariantList row;
        row.reserve(m_fieldNames.size());
        for (int i = 0; i < m_fieldNames.size(); ++i)
            row.append(q.value(i));
        m_rows.append(row);
    }
    if (q.lastError().isValid()) {
        m_success = false;
        m_lastError = q.lastError().text();
    }
}

bool SqlQueryResult::next()
{
    if (!m_success || m_index + 1 >= m_rows.size())
        return false;
    ++m_index;
    return true;
}

QVariant SqlQueryResult::value(int index) const
{
    if (m_index < 0 || m_index >= m_rows.size())
        return QVariant();
    const QVariantList& row = m_rows.at(m_index);
    return (index >= 0 && index < row.size()) ? row.at(index) : QVariant();
}

QVariant SqlQueryResult::value(const QString& name) const
{
    const int idx = m_fieldNames.indexOf(name);
    return idx < 0 ? QVariant() : value(idx);
}

QVariant SqlQueryResult::operator[](const QString& name) const { return value(name); }
QStringList SqlQueryResult::fieldNames() const { return m_fieldNames; }
bool SqlQueryResult::isSuccess() const { return m_success; }
QString SqlQueryResult::lastError() const { return m_lastError; }

} // namespace Storage
