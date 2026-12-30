#ifndef QES_STORAGE_UPDATEBUILDER_H
#define QES_STORAGE_UPDATEBUILDER_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include <QString>
#include <QMap>
#include <QVariant>
#include <QList>

namespace Storage {

class STORAGE_EXPORT UpdateBuilder
{
public:
    UpdateBuilder() = default;
    explicit UpdateBuilder(const QString& table);

    UpdateBuilder& table(const QString& table);
    UpdateBuilder& set(const QString& field, const QVariant& value);
    UpdateBuilder& set(const QMap<QString, QVariant>& data);

    UpdateBuilder& where(const QString& field, const QString& op, const QVariant& value);
    UpdateBuilder& andWhere(const QString& field, const QString& op, const QVariant& value);
    UpdateBuilder& orWhere(const QString& field, const QString& op, const QVariant& value);
    UpdateBuilder& whereEqual(const QString& field, const QVariant& value);
    UpdateBuilder& whereNotEqual(const QString& field, const QVariant& value);
    UpdateBuilder& whereGreater(const QString& field, const QVariant& value);
    UpdateBuilder& whereLess(const QString& field, const QVariant& value);
    UpdateBuilder& whereLike(const QString& field, const QString& pattern);
    UpdateBuilder& whereIn(const QString& field, const QVariantList& values);
    UpdateBuilder& whereBetween(const QString& field, const QVariant& low, const QVariant& high);
    UpdateBuilder& whereNull(const QString& field);
    UpdateBuilder& whereNotNull(const QString& field);

    QString table() const { return m_table; }
    QMap<QString, QVariant> data() const { return m_data; }
    QList<Condition> conditions() const { return m_conditions; }
    void clear();

private:
    QString m_table;
    QMap<QString, QVariant> m_data;
    QList<Condition> m_conditions;

    void addCondition(const QString& field, const QString& op,
                      const QVariantList& values, const QString& connector);
};

} // namespace Storage

#endif // QES_STORAGE_UPDATEBUILDER_H
