#-------------------------------------------------
# PermissionCore - 权限核心库（固定加载，不随权限插件启停）
#
# 职责：
#   * 权限点声明注册表（稳定 key -> 元数据，仅内存）；
#   * 控件权限守卫（QES_PERMISSION_BIND / bindWidgetPermission）；
#   * 权限存储（Storage ORM：Entity/Repository/Query 做 CRUD，键授权 role_permissions(role_id, permission_key)）；
#   * PermissionManager 门面与后台执行器（登录、用户/角色 CRUD、权限判定）。
#
# 之所以放到 Libs：其它功能插件（设置、换肤等）需要链接本库来注册权限点、
# 绑定控件；且 Application 在启动阶段固定初始化本库（不依赖 PermissionPlugin
# 是否启用，避免通过插件开关绕过登录）。只有 QESRuntime.json 顶层的解锁串与
# 数据库首次初始化写入的加密解锁串一致时才跳过权限加载（bypass），否则强制
# 启用权限校验；未启动/失败时 fail-closed（拒绝并隐藏）。
#
# 公开头在 api/，由 INC_HEADERS 平铺导出到 include/Libs/PermissionCore；
# 内部头（Schema/Store/Bridge）不放入 api/，也不导出。
#
# 本库为对外发布的独立 DLL：只通过接口（PermissionManager /
# PermissionRegistry / PermissionGuard）被插件访问，不依赖 QESCore，
# 不继承 QES::Module / ServiceModule，后台执行器自持 QThread。
#-------------------------------------------------
QT += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = PermissionCore
CONFIG += c++11 comm_build
DEFINES += PERMISSIONCORE_LIBRARY QT_DEPRECATED_WARNINGS

# 公开头自身用无目录前缀互相 include（api/ 平铺）
INCLUDEPATH += $$PWD/api
# 依赖 Storage 库的导出头与导入库
INCLUDEPATH += $$G_INC_ROOT/Libs/Storage
LIBS += -lStorage

SOURCES += \
    PermissionTypes.cpp \
    PermissionRegistry.cpp \
    PermissionStore.cpp \
    PermissionManager.cpp \
    PermissionBridge.cpp \
    PermissionGuard.cpp

# 仅列库内部头；api/ 公开头由 INC_HEADERS 统一并入 HEADERS（避免 moc 重复规则）
HEADERS += \
    PermissionSchema.h \
    PermissionStore.h \
    PermissionBridge.h

# 对外公开头（common_base.prf 平铺拷贝到 include/Libs/PermissionCore）
INC_HEADERS = \
    api\\PermissionCore_global.h \
    api\\PermissionTypes.h \
    api\\PermissionRegistry.h \
    api\\PermissionManager.h \
    api\\PermissionGuard.h

unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
