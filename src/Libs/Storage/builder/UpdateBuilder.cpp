#include "UpdateBuilder.h"

namespace Storage {

UpdateBuilder::UpdateBuilder(const QString& table) : m_table(table) {}

UpdateBuilder& UpdateBuilder::table(const QString& table)
{ m_table = table; return *this; }

UpdateBuilder& UpdateBuilder::set(const QString& field, const QVariant& value)
{ m_data[field] = value; return *this; }

UpdateBuilder& UpdateBuilder::set(const QMap<QString, QVariant>& data)
{
    for (auto it = data.begin(); it != data.end(); ++it)
        m_data[it.key()] = it.value();
    return *this;
}

UpdateBuilder& UpdateBuilder::where(const QString& field, const QString& op, const QVariant& value)
{ addCondition(field, op, {value}, QString()); return *this; }
UpdateBuilder& UpdateBuilder::andWhere(const QString& field, const QString& op, const QVariant& value)
{ addCondition(field, op, {value}, QStringLiteral("AND")); return *this; }
UpdateBuilder& UpdateBuilder::orWhere(const QString& field, const QString& op, const QVariant& value)
{ addCondition(field, op, {value}, QStringLiteral("OR")); return *this; }
UpdateBuilder& UpdateBuilder::whereEqual(const QString& field, const QVariant& value)
{ return where(field, "=", value); }
UpdateBuilder& UpdateBuilder::whereNotEqual(const QString& field, const QVariant& value)
{ return where(field, "!=", value); }
UpdateBuilder& UpdateBuilder::whereGreater(const QString& field, const QVariant& value)
{ return where(field, ">", value); }
UpdateBuilder& UpdateBuilder::whereLess(const QString& field, const QVariant& value)
{ return where(field, "<", value); }
UpdateBuilder& UpdateBuilder::whereLike(const QString& field, const QString& pattern)
{ return where(field, "LIKE", pattern); }
UpdateBuilder& UpdateBuilder::whereIn(const QString& field, const QVariantList& values)
{ addCondition(field, "IN", values, QStringLiteral("AND")); return *this; }
UpdateBuilder& UpdateBuilder::whereBetween(const QString& field, const QVariant& low, const QVariant& high)
{ addCondition(field, "BETWEEN", {low, high}, QStringLiteral("AND")); return *this; }
UpdateBuilder& UpdateBuilder::whereNull(const QString& field)
{ addCondition(field, "IS NULL", {}, QStringLiteral("AND")); return *this; }
UpdateBuilder& UpdateBuilder::whereNotNull(const QString& field)
{ addCondition(field, "IS NOT NULL", {}, QStringLiteral("AND")); return *this; }

void UpdateBuilder::clear()
{ m_table.clear(); m_data.clear(); m_conditions.clear(); }

void UpdateBuilder::addCondition(const QString& field, const QString& op,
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
