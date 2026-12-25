#-------------------------------------------------
# PermissionPlugin - 权限管理插件（General 基础能力插件）
#
# 核心能力（类型/注册表/存储/Manager/Guard）位于 Libs/PermissionCore，本插件
# 只负责交互逻辑：
#   1. QES::ui::UiExtension 入口：启动 PermissionManager，由 AppWindowListener 装配界面；
#   2. PermissionClient：AppWindowListener 实现，登录窗/管理界面信号接到 PermissionManager；
#   3. PermissionWidgetFactory + Default*Widget：默认登录窗与管理界面。
#
# 权限点由各功能插件在创建控件处通过 QES_PERMISSION_BIND 注册并绑定显隐，
# 角色授权按稳定 key 保存到 role_permissions(role_id, permission_key)。
#-------------------------------------------------
QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = PermissionPlugin
CONFIG += plugin c++11
DEFINES += QT_DEPRECATED_WARNINGS PERMISSION_LIBRARY

# 对外接口头所在目录（其它插件 DEPENDS 本插件时也拿到该路径）
INCLUDEPATH += $$PWD/api

# 界面插件依赖（与 json depends 对应）：UiFramework 提供 AppWindow / 监听器，
# Frameless 提供无边框窗口包装与标题栏 API
DEPENDS = UiFramework Frameless

# 权限核心库：公开头与导入库（QES_PERMISSION_BIND / PermissionManager 等）
INCLUDEPATH += $$G_INC_ROOT/Libs/PermissionCore
LIBS += -lPermissionCore

SOURCES += \
    PermissionPlugin.cpp \
    PermissionClient.cpp \
    PermissionWidgetFactory.cpp \
    DefaultLogin.cpp \
    DefaultLoginWidget.cpp \
    DefaultUserManagerWidget.cpp \
    DefaultRoleManagerWidget.cpp \
    DefaultPermissionPointWidget.cpp \
    DefaultAdminCenterWidget.cpp \
    DefaultBypassSwitchWidget.cpp

# api/ 下的公开头只由 INC_HEADERS 提供（common_base.prf 会自动并入 HEADERS），
# 不要在这里重复列出，否则 qmake 会为同一个头文件生成重复 moc 规则。
HEADERS += \
    PermissionPlugin.h \
    PermissionClient.h \
    WidgetSupport.h \
    DefaultLogin.h \
    DefaultLoginWidget.h \
    DefaultUserManagerWidget.h \
    DefaultRoleManagerWidget.h \
    DefaultPermissionPointWidget.h \
    DefaultAdminCenterWidget.h \
    DefaultBypassSwitchWidget.h

# 对外公开头：平铺拷贝到 include/Plugins/General/PermissionPlugin/，
# DEPENDS = PermissionPlugin 的插件通过 api/ 路径直接 include。
INC_HEADERS = \
    api\\Permission_global.h \
    api\\IPermissionWidgets.h

DISTFILES += PermissionPlugin.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
