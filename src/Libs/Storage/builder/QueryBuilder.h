#ifndef QES_STORAGE_QUERYBUILDER_H
#define QES_STORAGE_QUERYBUILDER_H

#include "Storage_global.h"
#include "SqlConfig.h"
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace Storage {

class STORAGE_EXPORT QueryBuilder
{
public:
    QueryBuilder() = default;
    explicit QueryBuilder(const QString& table);

    QueryBuilder& from(const QString& table);

    /// 普通列（会被方言 quoteIdentifier 引用）
    QueryBuilder& select(const QString& columns);      // 逗号分隔的列名
    QueryBuilder& select(const QStringList& columns);
    /// 原生表达式（不引用，如 "COUNT(*)"、"MAX(age) AS max_age"）
    QueryBuilder& selectRaw(const QString& expression);

    // ---------- 条件 ----------
    QueryBuilder& where(const QString& field, const QString& op, const QVariant& value);
    QueryBuilder& andWhere(const QString& field, const QString& op, const QVariant& value);
    QueryBuilder& orWhere(const QString& field, const QString& op, const QVariant& value);
    QueryBuilder& whereEqual(const QString& field, const QVariant& value);
    QueryBuilder& whereNotEqual(const QString& field, const QVariant& value);
    QueryBuilder& whereGreater(const QString& field, const QVariant& value);
    QueryBuilder& whereGreaterOrEqual(const QString& field, const QVariant& value);
    QueryBuilder& whereLess(const QString& field, const QVariant& value);
    QueryBuilder& whereLessOrEqual(const QString& field, const QVariant& value);
    QueryBuilder& whereLike(const QString& field, const QString& pattern);
    QueryBuilder& whereIn(const QString& field, const QVariantList& values);
    QueryBuilder& whereBetween(const QString& field, const QVariant& low, const QVariant& high);
    QueryBuilder& whereNull(const QString& field);
    QueryBuilder& whereNotNull(const QString& field);

    // ---------- 排序 / 分页 ----------
    QueryBuilder& orderBy(const QString& field, bool ascending = true);
    QueryBuilder& orderByDesc(const QString& field);
    QueryBuilder& limit(int limit);
    QueryBuilder& offset(int offset);
    QueryBuilder& page(int pageNumber, int pageSize);   // 页码从 1 开始

    // ---------- 读取 ----------
    QString table() const { return m_table; }
    QStringList columns() const { return m_columns; }
    QStringList rawColumns() const { return m_rawColumns; }
    QList<Condition> conditions() const { return m_conditions; }
    QString orderBy() const { return m_orderBy; }
    int limit() const { return m_limit; }
    int offset() const { return m_offset; }

    /// 清空投影 / 排序 / 分页，只保留表与条件（COUNT 等聚合复用）
    QueryBuilder& stripProjection();
    void clear();

private:
    QString m_table;
    QStringList m_columns;
    QStringList m_rawColumns;
    QList<Condition> m_conditions;
    QString m_orderBy;
    int m_limit = 0;
    int m_offset = 0;

    void addCondition(const QString& field, const QString& op,
                      const QVariantList& values, const QString& connector);
};

} // namespace Storage

#endif // QES_STORAGE_QUERYBUILDER_H
