#ifndef QES_STORAGE_ORM_TABLEMETA_H
#define QES_STORAGE_ORM_TABLEMETA_H

#include "TableTraits.h"
#include "Column.h"
#include <QString>
#include <QStringList>
#include <QList>
#include <QMap>
#include <QVariant>
#include <QByteArray>
#include <QDateTime>
#include <QDate>

namespace Storage {

// ======================================================================
// TableMeta — 把 TableTraits<T>::visit() 的「编译期字段清单」物化成运行期列描述
// ======================================================================
// TableTraits 本身只是一个协议（主模板仅声明，实现由用户特化提供）。
// 本层是库侧真正的「实现设施」：用 detail::MetaCollector 访问者收集每列的
// 名称、通用 SQL 类型、长度与 ColumnFlag，之后可用于：
//   1. createColumns() -> SqlConnection::createTable() 的列键（含 unique）
//   2. Orm::migrate<T>() 的表差异比对（缺列则 ALTER TABLE ADD COLUMN）
// 这样 Unique / NotNull 不再只是定义处的枚举值，而是真正被消费。
// ======================================================================

struct ColumnMeta
{
    QString name;
    QString type;                 // 通用类型名，由 SqlConnection::mapType 映射到方言
    int     length = 0;
    int     flags  = ColumnFlag::None;
    QVariant defaultValue;        // 预留：迁移时可用于填充已有行的默认值

    bool isPrimaryKey()    const { return flags & ColumnFlag::PrimaryKey; }
    bool isAutoIncrement() const { return flags & ColumnFlag::AutoIncrement; }
    bool isUnique()        const { return flags & ColumnFlag::Unique; }
    bool isNotNull()       const { return flags & ColumnFlag::NotNull; }
};

namespace detail {

// C++ 类型 -> 通用 SQL 类型。未特化的类型退化为 TEXT（三种方言都能接受），
// 需要更精确映射时在此处补一个特化即可。
template<typename T>
struct SqlType {
    static QString type()   { return QStringLiteral("TEXT"); }
    static int     length() { return 0; }
};

template<> struct SqlType<bool> {
    static QString type() { return QStringLiteral("BOOL"); }
    static int length() { return 0; }
};
template<> struct SqlType<short> {
    static QString type() { return QStringLiteral("SMALLINT"); }
    static int length() { return 0; }
};
template<> struct SqlType<int> {
    static QString type() { return QStringLiteral("INT"); }
    static int length() { return 0; }
};
template<> struct SqlType<qint64> {
    static QString type() { return QStringLiteral("BIGINT"); }
    static int length() { return 0; }
};
template<> struct SqlType<float> {
    static QString type() { return QStringLiteral("FLOAT"); }
    static int length() { return 0; }
};
template<> struct SqlType<double> {
    static QString type() { return QStringLiteral("DOUBLE"); }
    static int length() { return 0; }
};
template<> struct SqlType<QString> {
    static QString type()   { return QStringLiteral("VARCHAR"); }
    static int     length() { return 255; }
};
template<> struct SqlType<QByteArray> {
    static QString type() { return QStringLiteral("BLOB"); }
    static int length() { return 0; }
};
template<> struct SqlType<QDateTime> {
    static QString type() { return QStringLiteral("DATETIME"); }
    static int length() { return 0; }
};
template<> struct SqlType<QDate> {
    static QString type() { return QStringLiteral("DATE"); }
    static int length() { return 0; }
};

template<typename EntityType>
struct MetaCollector {
    QList<ColumnMeta> columns;
    template<typename T>
    void operator()(const char* colName, T EntityType::*, int flags) {
        ColumnMeta c;
        c.name   = QString::fromUtf8(colName);
        c.type   = SqlType<T>::type();
        c.length = SqlType<T>::length();
        c.flags  = flags;
        columns.append(c);
    }
};

// 按列名从实体实例上取值（供关系懒加载取外键 / 主键值）
template<typename EntityType>
struct FieldValueExtractor {
    const EntityType& entity;
    QString           field;
    QVariant          value;
    bool              found = false;
    template<typename T>
    void operator()(const char* colName, T EntityType::* ptr, int) {
        if (!found && field == QString::fromUtf8(colName)) {
            value = QVariant::fromValue(entity.*ptr);
            found = true;
        }
    }
};

template<typename EntityType>
inline QVariant fieldValue(const EntityType& entity, const char* field) {
    FieldValueExtractor<EntityType> ex{entity, QString::fromUtf8(field)};
    TableTraits<EntityType>::visit(ex);
    return ex.value;
}

} // namespace detail

template<typename EntityType>
struct TableMeta
{
    static QString tableName()
    { return QString::fromUtf8(TableTraits<EntityType>::tableName()); }

    static QList<ColumnMeta> columns() {
        detail::MetaCollector<EntityType> collector;
        TableTraits<EntityType>::visit(collector);
        return collector.columns;
    }

    /// 转成 SqlConnection::createTable() 接受的列描述
    static QList<QMap<QString, QVariant>> createColumns() {
        QList<QMap<QString, QVariant>> out;
        const QList<ColumnMeta> cols = columns();
        for (const ColumnMeta& c : cols) {
            QMap<QString, QVariant> col;
            col.insert(QStringLiteral("name"),       c.name);
            col.insert(QStringLiteral("type"),       c.type);
            col.insert(QStringLiteral("length"),     c.length);
            col.insert(QStringLiteral("nullable"),   !c.isNotNull() && !c.isPrimaryKey());
            col.insert(QStringLiteral("primaryKey"), c.isPrimaryKey());
            col.insert(QStringLiteral("autoInc"),    c.isAutoIncrement());
            col.insert(QStringLiteral("unique"),     c.isUnique());
            if (c.defaultValue.isValid())
                col.insert(QStringLiteral("default"), c.defaultValue);
            out.append(col);
        }
        return out;
    }

    static QString primaryKeyName() {
        const QList<ColumnMeta> cols = columns();
        for (const ColumnMeta& c : cols)
            if (c.isPrimaryKey()) return c.name;
        return QString();
    }

    /// 建表前的映射自检：返回空串表示合法
    static QString validate() {
        const QList<ColumnMeta> cols = columns();
        if (cols.isEmpty())
            return QStringLiteral("TableTraits 未提供任何列");
        QStringList names;
        int pkCount = 0;
        int autoIncCount = 0;
        for (const ColumnMeta& c : cols) {
            if (c.name.trimmed().isEmpty())
                return QStringLiteral("存在空列名");
            if (names.contains(c.name))
                return QStringLiteral("列名重复: %1").arg(c.name);
            names.append(c.name);
            if (c.isPrimaryKey()) ++pkCount;
            if (c.isAutoIncrement()) {
                ++autoIncCount;
                if (!c.isPrimaryKey())
                    return QStringLiteral("自增列必须同时是主键: %1").arg(c.name);
            }
        }
        if (pkCount > 1)
            return QStringLiteral("只能有一个主键，当前有 %1 个").arg(pkCount);
        if (autoIncCount > 1)
            return QStringLiteral("只能有一个自增列，当前有 %1 个").arg(autoIncCount);
        return QString();
    }
};

} // namespace Storage

#endif // QES_STORAGE_ORM_TABLEMETA_H
