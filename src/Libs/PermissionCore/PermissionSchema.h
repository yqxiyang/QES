#ifndef QES_PERMISSION_SCHEMA_H
#define QES_PERMISSION_SCHEMA_H

// ======================================================================
// 权限库 ORM 实体（核心库内部头，不导出）
// ======================================================================
// 五个 struct 继承 Storage::Entity<T>，由 TableTraits<T>::visit() 描述列，
// 直接复用 Storage ORM 的 CRUD 能力：
//   * 写入 / 更新 / 删除：insert() / update() / remove()
//   * 查询：find(id) / all() / query().whereEqual(...).find()
//   * 建表 / 迁移：Orm::migrate<T>()（Entity::migrate() 同义）
//
// 权限点元数据不落库：代码声明即目录，role_permissions 只保存
// (role_id, permission_key) 授权关系。
// ======================================================================

#include "Entity.h"
#include "TableTraits.h"
#include "Column.h"

#include <QString>

namespace Permission {

struct UserRow : Storage::Entity<UserRow> {
    int     user_id = 0;
    QString user_name;
    QString display_name;
    QString password_hash;
    bool    enabled = true;
    QString description;
    QString created_at;
    QString updated_at;
};

struct RoleRow : Storage::Entity<RoleRow> {
    int     role_id = 0;
    QString role_name;
    QString description;
    bool    enabled = true;
    QString created_at;
    QString updated_at;
};

struct UserRoleRow : Storage::Entity<UserRoleRow> {
    int id = 0;
    int user_id = 0;
    int role_id = 0;
};

struct RolePermissionRow : Storage::Entity<RolePermissionRow> {
    int     id = 0;
    int     role_id = 0;
    QString permission_key;
};

/// 系统设置键值表：保存权限解锁串密文等系统级配置
struct SettingRow : Storage::Entity<SettingRow> {
    int     id = 0;
    QString setting_key;
    QString setting_value;
    QString updated_at;
};

} // namespace Permission

namespace Storage {

template<> struct TableTraits<Permission::UserRow> {
    static const char* tableName() { return "users"; }
    template<typename F> static void visit(F&& f) {
        f("user_id",       &Permission::UserRow::user_id,
          ColumnFlag::PrimaryKey | ColumnFlag::AutoIncrement);
        f("user_name",     &Permission::UserRow::user_name,
          ColumnFlag::Unique | ColumnFlag::NotNull);
        f("display_name",  &Permission::UserRow::display_name,   ColumnFlag::None);
        f("password_hash", &Permission::UserRow::password_hash,  ColumnFlag::NotNull);
        f("enabled",       &Permission::UserRow::enabled,        ColumnFlag::NotNull);
        f("description",   &Permission::UserRow::description,    ColumnFlag::None);
        f("created_at",    &Permission::UserRow::created_at,     ColumnFlag::None);
        f("updated_at",    &Permission::UserRow::updated_at,     ColumnFlag::None);
    }
};

template<> struct TableTraits<Permission::RoleRow> {
    static const char* tableName() { return "roles"; }
    template<typename F> static void visit(F&& f) {
        f("role_id",    &Permission::RoleRow::role_id,
          ColumnFlag::PrimaryKey | ColumnFlag::AutoIncrement);
        f("role_name",  &Permission::RoleRow::role_name,
          ColumnFlag::Unique | ColumnFlag::NotNull);
        f("description",&Permission::RoleRow::description, ColumnFlag::None);
        f("enabled",    &Permission::RoleRow::enabled,     ColumnFlag::NotNull);
        f("created_at", &Permission::RoleRow::created_at,  ColumnFlag::None);
        f("updated_at", &Permission::RoleRow::updated_at,  ColumnFlag::None);
    }
};

template<> struct TableTraits<Permission::UserRoleRow> {
    static const char* tableName() { return "user_roles"; }
    template<typename F> static void visit(F&& f) {
        f("id",      &Permission::UserRoleRow::id,
          ColumnFlag::PrimaryKey | ColumnFlag::AutoIncrement);
        f("user_id", &Permission::UserRoleRow::user_id, ColumnFlag::NotNull);
        f("role_id", &Permission::UserRoleRow::role_id, ColumnFlag::NotNull);
    }
};

template<> struct TableTraits<Permission::RolePermissionRow> {
    static const char* tableName() { return "role_permissions"; }
    template<typename F> static void visit(F&& f) {
        f("id",             &Permission::RolePermissionRow::id,
          ColumnFlag::PrimaryKey | ColumnFlag::AutoIncrement);
        f("role_id",        &Permission::RolePermissionRow::role_id, ColumnFlag::NotNull);
        f("permission_key", &Permission::RolePermissionRow::permission_key,
          ColumnFlag::NotNull);
    }
};

template<> struct TableTraits<Permission::SettingRow> {
    static const char* tableName() { return "permission_settings"; }
    template<typename F> static void visit(F&& f) {
        f("id",            &Permission::SettingRow::id,
          ColumnFlag::PrimaryKey | ColumnFlag::AutoIncrement);
        f("setting_key",   &Permission::SettingRow::setting_key,
          ColumnFlag::Unique | ColumnFlag::NotNull);
        f("setting_value", &Permission::SettingRow::setting_value, ColumnFlag::NotNull);
        f("updated_at",    &Permission::SettingRow::updated_at,    ColumnFlag::None);
    }
};

} // namespace Storage

#endif // QES_PERMISSION_SCHEMA_H
