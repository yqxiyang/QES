#ifndef QES_STORAGE_ORM_QUERY_H
#define QES_STORAGE_ORM_QUERY_H

#include "TableTraits.h"
#include "QueryBuilder.h"
#include "SqlConfig.h"
#include "Repository.h"
#include <QString>
#include <QVariant>
#include <QList>

namespace Storage {

template<typename EntityType>
class Query {
public:
    Query() : m_table(TableTraits<EntityType>::tableName()) {}
    explicit Query(const QString& table) : m_table(table) {}

    Query& where(const char* field, const char* op, const QVariant& value)
        { addCondition(field, op, QVariantList{value}, QString()); return *this; }
    Query& andWhere(const char* field, const char* op, const QVariant& value)
        { addCondition(field, op, QVariantList{value}, QStringLiteral("AND")); return *this; }
    Query& orWhere(const char* field, const char* op, const QVariant& value)
        { addCondition(field, op, QVariantList{value}, QStringLiteral("OR")); return *this; }

    Query& whereEqual(const char* f, const QVariant& v)          { return andWhere(f, "=", v); }
    Query& whereNotEqual(const char* f, const QVariant& v)       { return andWhere(f, "!=", v); }
    Query& whereGreater(const char* f, const QVariant& v)        { return andWhere(f, ">", v); }
    Query& whereGreaterOrEqual(const char* f, const QVariant& v){ return andWhere(f, ">=", v); }
    Query& whereLess(const char* f, const QVariant& v)          { return andWhere(f, "<", v); }
    Query& whereLessOrEqual(const char* f, const QVariant& v)   { return andWhere(f, "<=", v); }
    Query& whereLike(const char* f, const QString& p)            { return andWhere(f, "LIKE", p); }
    Query& whereIn(const char* f, const QVariantList& vs)
        { addCondition(f, "IN", vs, QStringLiteral("AND")); return *this; }
    Query& whereBetween(const char* f, const QVariant& lo, const QVariant& hi)
        { addCondition(f, "BETWEEN", QVariantList{lo, hi}, QStringLiteral("AND")); return *this; }
    Query& whereNull(const char* f)
        { addCondition(f, "IS NULL", {}, QStringLiteral("AND")); return *this; }
    Query& whereNotNull(const char* f)
        { addCondition(f, "IS NOT NULL", {}, QStringLiteral("AND")); return *this; }

    Query& orderBy(const char* field, bool asc = true) {
        m_orderBy = QString(field) + (asc ? QStringLiteral(" ASC") : QStringLiteral(" DESC"));
        return *this;
    }
    Query& orderByDesc(const char* field) { return orderBy(field, false); }
    Query& limit(int n)  { m_limit = n; return *this; }
    Query& offset(int n) { m_offset = n; return *this; }
    Query& page(int pageNumber, int pageSize) {
        m_limit  = qMax(1, pageSize);
        m_offset = (qMax(1, pageNumber) - 1) * m_limit;
        return *this;
    }

    // ---------- 终端方法 ----------
    QList<EntityType> find() {
        Repository<EntityType> repo;
        return repo.findBy(toBuilder());
    }
    EntityType first() {
        auto list = limit(1).find();
        return list.isEmpty() ? EntityType() : list.first();
    }
    int count() {
        Repository<EntityType> repo;
        return repo.count(toBuilder());
    }

    QueryBuilder toBuilder() const {
        QueryBuilder qb(m_table);
        for (int i = 0; i < m_conditions.size(); ++i) {
            const Condition& c = m_conditions.at(i);
            const bool isFirst = (i == 0);
            const bool isOr = (!isFirst && c.connector == QStringLiteral("OR"));
            const QString field = c.field;
            const QString op = c.op;
            if (op.toUpper() == QStringLiteral("IN")) {
                qb.whereIn(field, c.value);
            } else if (op.toUpper() == QStringLiteral("BETWEEN") && c.value.size() >= 2) {
                qb.whereBetween(field, c.value.at(0), c.value.at(1));
            } else if (op.toUpper() == QStringLiteral("IS NULL")) {
                qb.whereNull(field);
            } else if (op.toUpper() == QStringLiteral("IS NOT NULL")) {
                qb.whereNotNull(field);
            } else if (isFirst) {
                qb.where(field, op, c.value.value(0));
            } else if (isOr) {
                qb.orWhere(field, op, c.value.value(0));
            } else {
                qb.andWhere(field, op, c.value.value(0));
            }
        }
        if (!m_orderBy.isEmpty()) {
            const int spaceIdx = m_orderBy.lastIndexOf(' ');
            const QString fieldPart = m_orderBy.left(spaceIdx);
            const bool asc = !m_orderBy.endsWith(QStringLiteral("DESC"), Qt::CaseInsensitive);
            qb.orderBy(fieldPart, asc);
        }
        if (m_limit > 0) {
            qb.limit(m_limit);
            if (m_offset > 0) qb.offset(m_offset);
        }
        return qb;
    }

    void clear() { m_conditions.clear(); m_orderBy.clear(); m_limit = 0; m_offset = 0; }

private:
    QString m_table;
    QList<Condition> m_conditions;
    QString m_orderBy;
    int m_limit = 0;
    int m_offset = 0;

    void addCondition(const QString& field, const QString& op,
                      const QVariantList& values, const QString& connector) {
        Condition cond;
        cond.field = field;
        cond.op = op;
        cond.value = values;
        cond.connector = connector;
        m_conditions.append(cond);
    }
};

} // namespace Storage

#endif // QES_STORAGE_ORM_QUERY_H
