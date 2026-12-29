#include "DeleteBuilder.h"

namespace Storage {

DeleteBuilder::DeleteBuilder(const QString& table) : m_table(table) {}

DeleteBuilder& DeleteBuilder::from(const QString& table)
{ m_table = table; return *this; }

DeleteBuilder& DeleteBuilder::where(const QString& field, const QString& op, const QVariant& value)
{ addCondition(field, op, {value}, QString()); return *this; }
DeleteBuilder& DeleteBuilder::andWhere(const QString& field, const QString& op, const QVariant& value)
{ addCondition(field, op, {value}, QStringLiteral("AND")); return *this; }
DeleteBuilder& DeleteBuilder::orWhere(const QString& field, const QString& op, const QVariant& value)
{ addCondition(field, op, {value}, QStringLiteral("OR")); return *this; }
DeleteBuilder& DeleteBuilder::whereEqual(const QString& field, const QVariant& value)
{ return where(field, "=", value); }
DeleteBuilder& DeleteBuilder::whereNotEqual(const QString& field, const QVariant& value)
{ return where(field, "!=", value); }
DeleteBuilder& DeleteBuilder::whereGreater(const QString& field, const QVariant& value)
{ return where(field, ">", value); }
DeleteBuilder& DeleteBuilder::whereLess(const QString& field, const QVariant& value)
{ return where(field, "<", value); }
DeleteBuilder& DeleteBuilder::whereIn(const QString& field, const QVariantList& values)
{ addCondition(field, "IN", values, QStringLiteral("AND")); return *this; }
DeleteBuilder& DeleteBuilder::whereBetween(const QString& field, const QVariant& low, const QVariant& high)
{ addCondition(field, "BETWEEN", {low, high}, QStringLiteral("AND")); return *this; }
DeleteBuilder& DeleteBuilder::whereNull(const QString& field)
{ addCondition(field, "IS NULL", {}, QStringLiteral("AND")); return *this; }
DeleteBuilder& DeleteBuilder::whereNotNull(const QString& field)
{ addCondition(field, "IS NOT NULL", {}, QStringLiteral("AND")); return *this; }

void DeleteBuilder::clear()
{ m_table.clear(); m_conditions.clear(); }

void DeleteBuilder::addCondition(const QString& field, const QString& op,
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
