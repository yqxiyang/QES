#include "QueryBuilder.h"

namespace Storage {

QueryBuilder::QueryBuilder(const QString& table) : m_table(table) {}

QueryBuilder& QueryBuilder::from(const QString& table)
{
    m_table = table;
    return *this;
}

QueryBuilder& QueryBuilder::select(const QString& columns)
{
    const QStringList raw = columns.split(',', Qt::SkipEmptyParts);
    for (const QString& col : raw)
        m_columns << col.trimmed();
    return *this;
}

QueryBuilder& QueryBuilder::select(const QStringList& columns)
{
    m_columns = columns;
    return *this;
}

QueryBuilder& QueryBuilder::selectRaw(const QString& expression)
{
    if (!expression.trimmed().isEmpty())
        m_rawColumns << expression.trimmed();
    return *this;
}

QueryBuilder& QueryBuilder::where(const QString& field, const QString& op, const QVariant& value)
{
    addCondition(field, op, {value}, QString());
    return *this;
}

QueryBuilder& QueryBuilder::andWhere(const QString& field, const QString& op, const QVariant& value)
{
    addCondition(field, op, {value}, QStringLiteral("AND"));
    return *this;
}

QueryBuilder& QueryBuilder::orWhere(const QString& field, const QString& op, const QVariant& value)
{
    addCondition(field, op, {value}, QStringLiteral("OR"));
    return *this;
}

QueryBuilder& QueryBuilder::whereEqual(const QString& field, const QVariant& value)
{ return where(field, "=", value); }
QueryBuilder& QueryBuilder::whereNotEqual(const QString& field, const QVariant& value)
{ return where(field, "!=", value); }
QueryBuilder& QueryBuilder::whereGreater(const QString& field, const QVariant& value)
{ return where(field, ">", value); }
QueryBuilder& QueryBuilder::whereGreaterOrEqual(const QString& field, const QVariant& value)
{ return where(field, ">=", value); }
QueryBuilder& QueryBuilder::whereLess(const QString& field, const QVariant& value)
{ return where(field, "<", value); }
QueryBuilder& QueryBuilder::whereLessOrEqual(const QString& field, const QVariant& value)
{ return where(field, "<=", value); }
QueryBuilder& QueryBuilder::whereLike(const QString& field, const QString& pattern)
{ return where(field, "LIKE", pattern); }
QueryBuilder& QueryBuilder::whereIn(const QString& field, const QVariantList& values)
{ addCondition(field, "IN", values, QStringLiteral("AND")); return *this; }
QueryBuilder& QueryBuilder::whereBetween(const QString& field, const QVariant& low, const QVariant& high)
{ addCondition(field, "BETWEEN", {low, high}, QStringLiteral("AND")); return *this; }
QueryBuilder& QueryBuilder::whereNull(const QString& field)
{ addCondition(field, "IS NULL", {}, QStringLiteral("AND")); return *this; }
QueryBuilder& QueryBuilder::whereNotNull(const QString& field)
{ addCondition(field, "IS NOT NULL", {}, QStringLiteral("AND")); return *this; }

QueryBuilder& QueryBuilder::orderBy(const QString& field, bool ascending)
{
    m_orderBy = field.trimmed() + (ascending ? QStringLiteral(" ASC") : QStringLiteral(" DESC"));
    return *this;
}

QueryBuilder& QueryBuilder::orderByDesc(const QString& field)
{ return orderBy(field, false); }

QueryBuilder& QueryBuilder::limit(int limit)   { m_limit = limit; return *this; }
QueryBuilder& QueryBuilder::offset(int offset) { m_offset = offset; return *this; }

QueryBuilder& QueryBuilder::page(int pageNumber, int pageSize)
{
    m_limit = qMax(1, pageSize);
    m_offset = (qMax(1, pageNumber) - 1) * m_limit;
    return *this;
}

QueryBuilder& QueryBuilder::stripProjection()
{
    m_columns.clear();
    m_rawColumns.clear();
    m_orderBy.clear();
    m_limit = 0;
    m_offset = 0;
    return *this;
}

void QueryBuilder::clear()
{
    m_table.clear();
    m_columns.clear();
    m_rawColumns.clear();
    m_conditions.clear();
    m_orderBy.clear();
    m_limit = 0;
    m_offset = 0;
}

void QueryBuilder::addCondition(const QString& field, const QString& op,
                                const QVariantList& values, const QString& connector)
{
    Condition cond;
    cond.field = field;
    cond.op = op;
    cond.value = values;
    cond.connector = connector;
    m_conditions.append(cond);
}

} // namespace Storage
