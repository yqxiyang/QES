#include "InsertBuilder.h"

namespace Storage {

InsertBuilder::InsertBuilder(const QString& table) : m_table(table) {}

InsertBuilder& InsertBuilder::into(const QString& table)
{ m_table = table; return *this; }

InsertBuilder& InsertBuilder::value(const QString& field, const QVariant& value)
{ m_data[field] = value; return *this; }

InsertBuilder& InsertBuilder::values(const QMap<QString, QVariant>& data)
{
    for (auto it = data.begin(); it != data.end(); ++it)
        m_data[it.key()] = it.value();
    return *this;
}

void InsertBuilder::clear()
{ m_table.clear(); m_data.clear(); }

} // namespace Storage
