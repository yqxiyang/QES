#-------------------------------------------------
# Storage - QES 的 SQL 存储库（由 QManager/Storage 迁移并精简）
# 只做 SQL：连接 / 方言 / 查询构建器 / ORM，不再抽象「文件 / 网络」等存储后端。
# 源码按职责分目录：core/（接口与工厂）、builder/（查询描述）、
# sql/（SQL 连接实现）、orm/（ORM：traits 协议 + 列元数据 + DDL/迁移 +
# 事务 + 关系懒加载）、dialects/（方言实现）。
# 注意：公开头只在 DLL 重链时由 xcopy 刷新到 include/Libs/Storage，
# 仅改 .h 而未触发链接时需强制重编译一次才能同步导出目录。
# 新增一种 SQL 方言：在 dialects/ 下实现 XxxConnection + XxxStorageManager，
# 再用 QES_REGISTER_SQL_DRIVER("QXXX", XxxStorageManager) 注册即可。
#-------------------------------------------------
QT -= gui
QT += core sql

TEMPLATE = lib
TARGET = Storage
CONFIG += c++11 comm_build
DEFINES += STORAGE_LIBRARY QT_DEPRECATED_WARNINGS

# 公开头之间一律用无目录前缀的 #include "Xxx.h" 互相引用：
# 库内编译靠下面各子目录进 INCLUDEPATH，外部使用靠导出目录（平铺）解析。
# $$PWD 已由 common_base.prf 的 SRC_INC 加入 INCLUDEPATH。
INCLUDEPATH += $$PWD/core $$PWD/builder $$PWD/sql $$PWD/orm $$PWD/dialects

SOURCES += \
    core/SqlStorageManager.cpp \
    core/SqlStorageFactory.cpp \
    builder/QueryBuilder.cpp \
    builder/InsertBuilder.cpp \
    builder/UpdateBuilder.cpp \
    builder/DeleteBuilder.cpp \
    sql/SqlConnection.cpp \
    sql/SqlQueryResult.cpp \
    orm/Orm.cpp \
    dialects/SQLiteConnection.cpp \
    dialects/SQLiteStorageManager.cpp \
    dialects/MySqlConnection.cpp \
    dialects/MySqlStorageManager.cpp \
    dialects/PgSqlConnection.cpp \
    dialects/PgSqlStorageManager.cpp

HEADERS += \
    sql/SqlQueryResult.h \
    dialects/SQLiteConnection.h \
    dialects/SQLiteStorageManager.h \
    dialects/MySqlConnection.h \
    dialects/MySqlStorageManager.h \
    dialects/PgSqlConnection.h \
    dialects/PgSqlStorageManager.h

#======================================================================
# 对外导出接口（Libs 的导出边界）
#----------------------------------------------------------------------
# common_base.prf 把 INC_HEADERS 逐个拷到 include/Libs/Storage（平铺，不留子目录）。
# 与插件不同：插件靠 api/ 目录 + DEPENDS 暴露接口，库只认本清单。
# 清单写带子目录的相对路径，拷贝后仍是不带前缀的平铺头，外部 include 不变。
# 未列入本清单的头（sql/SqlQueryResult.h、dialects/*.h）一律不对外，
# 也不应带 STORAGE_EXPORT。
#======================================================================

# 直接操作连接层 —— core：导出宏 / 配置 / 结果接口 / 连接接口 / 管理器与工厂
INC_HEADERS = \
    core/Storage_global.h \
    core/SqlConfig.h \
    core/IQueryResult.h \
    core/IConnection.h \
    core/SqlStorageManager.h \
    core/SqlStorageFactory.h

# 直接操作连接层 —— builder：四个查询构建器（IConnection / Repository 签名依赖）
INC_HEADERS += \
    builder/QueryBuilder.h \
    builder/InsertBuilder.h \
    builder/UpdateBuilder.h \
    builder/DeleteBuilder.h

# 直接操作连接层 —— sql：方言基类（新增 SQL 方言的扩展点）
INC_HEADERS += \
    sql/SqlConnection.h

# ORM 层 —— orm：全局配置、traits 协议与列元数据、实体/查询/仓储/关系/事务
INC_HEADERS += \
    orm/Orm.h \
    orm/Column.h \
    orm/TableTraits.h \
    orm/TableMeta.h \
    orm/Transaction.h \
    orm/Entity.h \
    orm/Query.h \
    orm/Repository.h \
    orm/Relation.h

unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
