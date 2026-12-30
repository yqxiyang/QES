#ifndef QES_STORAGE_INSERTBUILDER_H
#define QES_STORAGE_INSERTBUILDER_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include <QString>
#include <QMap>
#include <QVariant>

namespace Storage {

class STORAGE_EXPORT InsertBuilder
{
public:
    InsertBuilder() = default;
    explicit InsertBuilder(const QString& table);

    InsertBuilder& into(const QString& table);
    InsertBuilder& value(const QString& field, const QVariant& value);
    InsertBuilder& values(const QMap<QString, QVariant>& data);

    QString table() const { return m_table; }
    QMap<QString, QVariant> data() const { return m_data; }
    void clear();

private:
    QString m_table;
    QMap<QString, QVariant> m_data;
};

} // namespace Storage

#endif // QES_STORAGE_INSERTBUILDER_H
