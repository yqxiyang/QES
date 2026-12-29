#ifndef QES_STORAGE_ORM_ENTITY_H
#define QES_STORAGE_ORM_ENTITY_H

#include "Repository.h"
#include "Query.h"
#include "Orm.h"
#include "Relation.h"
#include <QList>

namespace Storage {

// Entity<Derived> — CRTP 基类，ORM 唯一入口
//   struct User : Entity<User> { int id = 0; QString name; };
//   template<> struct TableTraits<User> { ... };
//   Orm::configure(config);  User u; u.name = "张三"; u.save();
// 除 CRUD 外，基类还提供：由 TableTraits 驱动的建表/迁移，以及关系懒加载。
template<typename Derived>
class Entity {
public:
    bool save()   { return repo().save(static_cast<Derived&>(*this)); }
    bool insert() { return repo().insert(static_cast<Derived&>(*this)); }
    bool update() { return repo().update(static_cast<Derived&>(*this)); }
    bool remove() { return repo().remove(static_cast<Derived&>(*this)); }

    static Derived find(const QVariant& id) { return repo().findById(id); }
    static QList<Derived> all()            { return repo().findAll(); }
    static Query<Derived> query()           { return Query<Derived>(); }
    static int count()                      { return repo().count(QueryBuilder(TableTraits<Derived>::tableName())); }

    // ---------- 由 TableTraits 驱动的 DDL ----------
    static bool createTable() { return Orm::createTable<Derived>(); }
    static bool dropTable()   { return Orm::dropTable<Derived>(); }
    static bool tableExists() { return Orm::tableExists<Derived>(); }
    /// 返回新增列数；-1 表示失败
    static int  migrate()     { return Orm::migrate<Derived>(); }

    // ---------- 关系懒加载（结果缓存随实体走，失效时显式清理）----------
    template<typename Foreign>
    const QList<Foreign>& hasMany(const char* localKey, const char* foreignKey) const {
        return m_relations.template hasMany<Foreign>(
                    static_cast<const Derived&>(*this), localKey, foreignKey);
    }

    template<typename Foreign>
    const Foreign& hasOne(const char* localKey, const char* foreignKey) const {
        return m_relations.template hasOne<Foreign>(
                    static_cast<const Derived&>(*this), localKey, foreignKey);
    }

    template<typename Foreign>
    const Foreign& belongsTo(const char* localKey) const {
        return m_relations.template belongsTo<Foreign>(
                    static_cast<const Derived&>(*this), localKey);
    }

    void invalidateRelations() const { m_relations.invalidate(); }
    const Relation::Loader<Derived>& relations() const { return m_relations; }

protected:
    ~Entity() = default;

private:
    static Repository<Derived>& repo() {
        static Repository<Derived> s_repo;
        return s_repo;
    }

    mutable Relation::Loader<Derived> m_relations;
};

} // namespace Storage

#endif // QES_STORAGE_ORM_ENTITY_H
