#ifndef QES_STORAGE_ORM_RELATION_H
#define QES_STORAGE_ORM_RELATION_H

#include "Orm.h"
#include "Repository.h"
#include "Query.h"
#include "TableMeta.h"
#include <QList>
#include <QMap>
#include <QSharedPointer>
#include <QString>
#include <QVariant>

namespace Storage {

namespace detail {
// 类型擦除缓存值：QSharedPointer<void> 在 MSVC 下会实例化 void&，故用虚基类
class CacheValue {
public:
    virtual ~CacheValue() = default;
};
template<typename V>
class CacheValueT : public CacheValue {
public:
    explicit CacheValueT(const V& v) : value(v) {}
    V value;
};
} // namespace detail

template<typename Local, typename Foreign> struct HasMany { const char* localKey; const char* foreignKey; };
template<typename Local, typename Foreign> struct HasOne  { const char* localKey; const char* foreignKey; };
template<typename Foreign, typename Local> struct BelongsTo { const char* foreignKey; const char* localKey; };

namespace Relation {

// ----------------------------------------------------------------------
// 立即加载（无缓存）：调用方自己提供关联值
// ----------------------------------------------------------------------
template<typename Foreign>
QList<Foreign> hasMany(const char* foreignKey, const QVariant& localValue) {
    if (!Orm::getConnection()) return {};
    Repository<Foreign> repo;
    return repo.findBy(Query<Foreign>().whereEqual(foreignKey, localValue).toBuilder());
}

template<typename Foreign>
Foreign belongsTo(const char*, const QVariant& foreignValue) {
    if (!Orm::getConnection()) return Foreign();
    return Repository<Foreign>().findById(foreignValue);
}

template<typename Foreign>
Foreign hasOne(const char* foreignKey, const QVariant& localValue) {
    auto list = hasMany<Foreign>(foreignKey, localValue);
    return list.isEmpty() ? Foreign() : list.first();
}

template<typename Local, typename Foreign>
QList<Foreign> load(const HasMany<Local, Foreign>& desc, const QVariant& v)
{ return hasMany<Foreign>(desc.foreignKey, v); }

template<typename Local, typename Foreign>
Foreign load(const HasOne<Local, Foreign>& desc, const QVariant& v)
{ return hasOne<Foreign>(desc.foreignKey, v); }

template<typename Foreign, typename Local>
Foreign load(const BelongsTo<Foreign, Local>& desc, const QVariant& v)
{ return belongsTo<Foreign>(desc.localKey, v); }

// ----------------------------------------------------------------------
// Loader<Owner> — 实体内声明的关系懒加载器
// ----------------------------------------------------------------------
// Entity<Derived> 自带一个 Loader<Derived> 成员，用户无需改动实体布局即可：
//   const QList<Post>& posts = user.hasMany<Post>("id", "user_id");
//   const User& author       = post.belongsTo<User>("user_id");
// 首次访问才查库，结果按关系键缓存在 Loader 内；invalidate() 可清空。
// 用 detail::CacheValue 虚基类做类型擦除，避免为每种 Foreign 声明 Q_DECLARE_METATYPE。
// ----------------------------------------------------------------------
template<typename Owner>
class Loader
{
public:
    Loader() = default;

    template<typename Foreign>
    const QList<Foreign>& hasMany(const Owner& owner, const char* localKey,
                                  const char* foreignKey) const {
        const QString key = QStringLiteral("hasMany:%1:%2")
                .arg(QString::fromUtf8(localKey), QString::fromUtf8(foreignKey));
        if (m_cache.contains(key))
            return cached<QList<Foreign>>(key);
        QList<Foreign> result;
        const QVariant v = detail::fieldValue(owner, localKey);
        if (Orm::getConnection() && v.isValid()) {
            Repository<Foreign> repo;
            result = repo.findBy(Query<Foreign>().whereEqual(foreignKey, v).toBuilder());
        }
        return store(key, result);
    }

    template<typename Foreign>
    const Foreign& hasOne(const Owner& owner, const char* localKey,
                          const char* foreignKey) const {
        const QString key = QStringLiteral("hasOne:%1:%2")
                .arg(QString::fromUtf8(localKey), QString::fromUtf8(foreignKey));
        if (m_cache.contains(key))
            return cached<Foreign>(key);
        Foreign result;
        const QVariant v = detail::fieldValue(owner, localKey);
        if (Orm::getConnection() && v.isValid())
            result = Relation::hasOne<Foreign>(foreignKey, v);
        return store(key, result);
    }

    /// localKey 是本实体上的外键列；按目标实体主键查找
    template<typename Foreign>
    const Foreign& belongsTo(const Owner& owner, const char* localKey) const {
        const QString key = QStringLiteral("belongsTo:%1").arg(QString::fromUtf8(localKey));
        if (m_cache.contains(key))
            return cached<Foreign>(key);
        Foreign result;
        const QVariant v = detail::fieldValue(owner, localKey);
        if (Orm::getConnection() && v.isValid())
            result = Repository<Foreign>().findById(v);
        return store(key, result);
    }

    void invalidate() { m_cache.clear(); }
    void invalidate(const QString& key) { m_cache.remove(key); }
    int  cacheSize() const { return m_cache.size(); }

private:
    mutable QMap<QString, QSharedPointer<detail::CacheValue>> m_cache;

    template<typename V>
    const V& cached(const QString& key) const {
        return qSharedPointerCast<detail::CacheValueT<V>>(m_cache.value(key))->value;
    }

    template<typename V>
    const V& store(const QString& key, const V& value) const {
        QSharedPointer<detail::CacheValueT<V>> p =
                QSharedPointer<detail::CacheValueT<V>>::create(value);
        m_cache.insert(key, p);
        return p->value;
    }
};

} // namespace Relation
} // namespace Storage

#endif // QES_STORAGE_ORM_RELATION_H
