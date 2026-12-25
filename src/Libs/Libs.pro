TEMPLATE = subdirs

SUBDIRS += \
    Storage \
    PermissionCore \
    QESCore \
    TinyLog \
    HighPerformanceNetwork

# QESCore 启动时按全局配置调用 Storage::Orm::configure，并固定启动权限核心；
# 其余库/插件只取连接
PermissionCore.depends += Storage
QESCore.depends += Storage PermissionCore
