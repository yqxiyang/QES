#ifndef QES_STORAGE_ORM_TABLETRAITS_H
#define QES_STORAGE_ORM_TABLETRAITS_H

#include "Column.h"

namespace Storage {

// ======================================================================
// 表映射 Traits 主模板（编译期反射协议）
// ======================================================================
// 本主模板故意是「不完整协议」：库侧不实现任何实体，必须由使用方显式特化，
// 提供两个静态方法：
//   1. tableName()      — 返回表名
//   2. visit(F&&)       — 逐字段调用 f(列名, 成员指针, 标志)
//
//   struct User : Entity<User> { int id = 0; QString name; };
//   template<> struct TableTraits<User> {
//       static const char* tableName() { return "users"; }
//       template<typename F> static void visit(F&& f) {
//           f("id",   &User::id,   ColumnFlag::PrimaryKey | ColumnFlag::AutoIncrement);
//           f("name", &User::name, ColumnFlag::NotNull | ColumnFlag::Unique);
//       }
//   };
//
// 库侧的消费者有三处，全部通过 visit(functor) 拿到字段清单：
//   - Repository<T> 的 7 个 detail:: 访问者（CRUD 字段映射）
//   - TableMeta<T> 的 MetaCollector（列元数据 / DDL / 迁移）
//   - Relation::Loader<T> 的 FieldValueExtractor（惰性关系取值）
// 因此「实现」永远在用户的特化里；未特化时由下面的 static_assert 给出明确报错。
// ======================================================================
template<typename Entity>
struct TableTraits {
    static_assert(sizeof(Entity) == 0,
                  "必须为实体特化 Storage::TableTraits<T>，提供 tableName() 与 visit(F&&)");
    static const char* tableName();
    template<typename F> static void visit(F&&);
};

} // namespace Storage

#endif // QES_STORAGE_ORM_TABLETRAITS_H
