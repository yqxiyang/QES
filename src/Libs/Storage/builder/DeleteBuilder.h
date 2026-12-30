#ifndef QES_STORAGE_DELETEBUILDER_H
#define QES_STORAGE_DELETEBUILDER_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include <QString>
#include <QVariant>
#include <QList>

namespace Storage {

class STORAGE_EXPORT DeleteBuilder
{
public:
    DeleteBuilder() = default;
    explicit DeleteBuilder(const QString& table);

    DeleteBuilder& from(const QString& table);

    DeleteBuilder& where(const QString& field, const QString& op, const QVariant& value);
    DeleteBuilder& andWhere(const QString& field, const QString& op, const QVariant& value);
    DeleteBuilder& orWhere(const QString& field, const QString& op, const QVariant& value);
    DeleteBuilder& whereEqual(const QString& field, const QVariant& value);
    DeleteBuilder& whereNotEqual(const QString& field, const QVariant& value);
    DeleteBuilder& whereGreater(const QString& field, const QVariant& value);
    DeleteBuilder& whereLess(const QString& field, const QVariant& value);
    DeleteBuilder& whereIn(const QString& field, const QVariantList& values);
    DeleteBuilder& whereBetween(const QString& field, const QVariant& low, const QVariant& high);
    DeleteBuilder& whereNull(const QString& field);
    DeleteBuilder& whereNotNull(const QString& field);

    QString table() const { return m_table; }
    QList<Condition> conditions() const { return m_conditions; }
    void clear();

private:
    QString m_table;
    QList<Condition> m_conditions;

    void addCondition(const QString& field, const QString& op,
                      const QVariantList& values, const QString& connector);
};

} // namespace Storage

#endif // QES_STORAGE_DELETEBUILDER_H
