#ifndef QES_STORAGE_ORM_REPOSITORY_H
#define QES_STORAGE_ORM_REPOSITORY_H

#include "TableTraits.h"
#include "Column.h"
#include "Orm.h"
#include "IConnection.h"
#include "InsertBuilder.h"
#include "UpdateBuilder.h"
#include "DeleteBuilder.h"
#include "QueryBuilder.h"
#include "IQueryResult.h"
#include <QVariant>
#include <QList>
#include <QDebug>

namespace Storage {




namespace detail {

template<typename EntityType>
struct InsertFiller {
    InsertBuilder& builder;
    const EntityType& entity;
    template<typename T>
    void operator()(const char* name, T EntityType::* ptr, int flags) const {
        if ((flags & ColumnFlag::PrimaryKey) && (flags & ColumnFlag::AutoIncrement))
            return;
        builder.value(name, entity.*ptr);
    }
};

template<typename EntityType>
struct UpdateFiller {
    UpdateBuilder& builder;
    const EntityType& entity;
    template<typename T>
    void operator()(const char* name, T EntityType::* ptr, int flags) const {
        if (flags & ColumnFlag::PrimaryKey) return;
        builder.set(name, entity.*ptr);
    }
};

template<typename EntityType>
struct AutoPkSetter {
    EntityType& entity;
    qint64 newId;
    template<typename T>
    void operator()(const char*, T EntityType::* ptr, int flags) const {
        if ((flags & ColumnFlag::PrimaryKey) && (flags & ColumnFlag::AutoIncrement))
            // visit 会对每个字段实例化本模板，static_cast<T>(qint64) 在 T=QString 时无法编译
            entity.*ptr = QVariant(newId).value<T>();
    }
};

template<typename EntityType>
struct PkExtractor {
    const EntityType& entity;
    QString name;
    QVariant value;
    bool found;

    explicit PkExtractor(const EntityType& e)
        : entity(e), name(), value(), found(false)
    {
    }

    template<typename T>
    void operator()(const char* colName, T EntityType::* ptr, int flags) {
        if ((flags & ColumnFlag::PrimaryKey) && !found) {
            name = QString::fromUtf8(colName);
            value = QVariant::fromValue(entity.*ptr);
            found = true;
        }
    }
};

template<typename EntityType>
struct PkIsSet {
    const EntityType& entity;
    bool result;

    explicit PkIsSet(const EntityType& e)
        : entity(e), result(false)
    {
    }

    template<typename T>
    void operator()(const char*, T EntityType::* ptr, int flags) {
        if (flags & ColumnFlag::PrimaryKey)
            result = (entity.*ptr != T());
    }
};

// MSVC 不允许「本地类的成员模板」(C2892)，故把 Finder 提到命名空间作用域
template<typename EntityType>
struct PkNameFinder {
    const char* name;

    PkNameFinder() : name(nullptr) {}

    template<typename T>
    void operator()(const char* colName, T EntityType::*, int flags) {
        if ((flags & ColumnFlag::PrimaryKey) && !name)
            name = colName;
    }
};

template<typename EntityType>
inline const char* findPkName() {
    PkNameFinder<EntityType> finder;
    TableTraits<EntityType>::visit(finder);
    return finder.name;
}

template<typename EntityType>
struct FromRowFiller {
    SharedQueryResult result;
    EntityType& entity;
    template<typename T>
    void operator()(const char* name, T EntityType::* ptr, int) const {
        entity.*ptr = result->value(QString::fromUtf8(name)).value<T>();
    }
};

} // namespace detail



template<typename EntityType>
class Repository {
public:
    Repository() = default;

    QList<EntityType> findAll() {
        auto conn = getConn();
        if (!conn) return {};
        QueryBuilder qb(TableTraits<EntityType>::tableName());
        return execSelect(conn, qb);
    }

    EntityType findById(const QVariant& id) {
        auto conn = getConn();
        if (!conn) return EntityType();
        const char* pkName = detail::findPkName<EntityType>();
        if (!pkName) {
            qWarning() << "Repository::findById — 未定义主键";
            return EntityType();
        }
        QueryBuilder qb(TableTraits<EntityType>::tableName());
        qb.whereEqual(pkName, id);
        auto list = execSelect(conn, qb);
        return list.isEmpty() ? EntityType() : list.first();
    }

    QList<EntityType> findBy(const QueryBuilder& query) {
        auto conn = getConn();
        if (!conn) return {};
        QueryBuilder _query = query;
        if(_query.table().isEmpty())
        {
            _query = _query.from(TableTraits<EntityType>::tableName());
        }

        return execSelect(conn, _query);
    }

    /// COUNT(*) 用 selectRaw 避免被 quoteIdentifier 引用成列名，结果按下标读取
    int count(const QueryBuilder& query) {
        auto conn = getConn();
        if (!conn) return 0;
        QueryBuilder cnt = query;
        cnt.stripProjection().selectRaw(QStringLiteral("COUNT(*)"));
        auto rs = conn->select(cnt);
        if (rs && rs->next())
            return rs->value(0).toInt();
        return 0;
    }

    bool insert(EntityType& entity) {
        auto conn = getConn();
        if (!conn) return false;
        InsertBuilder builder(TableTraits<EntityType>::tableName());
        TableTraits<EntityType>::visit(detail::InsertFiller<EntityType>{builder, entity});
        if (!conn->insert(builder)) {
            qWarning() << "Repository::insert failed:" << conn->lastError();
            return false;
        }
        TableTraits<EntityType>::visit(detail::AutoPkSetter<EntityType>{entity, conn->lastInsertId()});
        return true;
    }

    bool update(const EntityType& entity) {
        auto conn = getConn();
        if (!conn) return false;
        detail::PkExtractor<EntityType> pk{entity};
        TableTraits<EntityType>::visit(pk);
        if (!pk.found) {
            qWarning() << "Repository::update — 未定义主键";
            return false;
        }
        UpdateBuilder builder(TableTraits<EntityType>::tableName());
        TableTraits<EntityType>::visit(detail::UpdateFiller<EntityType>{builder, entity});
        builder.whereEqual(pk.name, pk.value);
        if (!conn->update(builder)) {
            qWarning() << "Repository::update failed:" << conn->lastError();
            return false;
        }
        return true;
    }

    bool save(EntityType& entity) {
        detail::PkIsSet<EntityType> checker{entity};
        TableTraits<EntityType>::visit(checker);
        return checker.result ? update(entity) : insert(entity);
    }

    bool remove(const EntityType& entity) {
        auto conn = getConn();
        if (!conn) return false;
        detail::PkExtractor<EntityType> pk{entity};
        TableTraits<EntityType>::visit(pk);
        if (!pk.found) {
            qWarning() << "Repository::remove — 未定义主键";
            return false;
        }
        DeleteBuilder builder(TableTraits<EntityType>::tableName());
        builder.whereEqual(pk.name, pk.value);
        if (!conn->remove(builder)) {
            qWarning() << "Repository::remove failed:" << conn->lastError();
            return false;
        }
        return true;
    }

private:
    static SharedConnection getConn() { return Orm::getConnection(); }

    QList<EntityType> execSelect(SharedConnection conn, const QueryBuilder& qb) {
        QList<EntityType> results;
        SharedQueryResult rs = conn->select(qb);
        if (!rs || !rs->isSuccess()) {
            qWarning() << "Repository::execSelect failed:"
                       << (rs ? rs->lastError() : QStringLiteral("null result"));
            return results;
        }
        while (rs->next()) {
            EntityType entity;
            TableTraits<EntityType>::visit(detail::FromRowFiller<EntityType>{rs, entity});
            results.append(entity);
        }
        return results;
    }
};

} // namespace Storage

#endif // QES_STORAGE_ORM_REPOSITORY_H
