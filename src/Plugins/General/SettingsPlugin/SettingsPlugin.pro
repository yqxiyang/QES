#-------------------------------------------------
# SettingsPlugin - 设置插件
# 标题栏设置按钮 + QTabWidget 设置对话框
# 对外导出 api/SettingsPage.h：任何插件注册一页即可出现在设置里
#-------------------------------------------------
QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = SettingsPlugin
CONFIG += plugin c++11
DEFINES += QT_DEPRECATED_WARNINGS SETTINGS_LIBRARY

# 导出接口头所在目录（其它插件通过 DEPENDS = SettingsPlugin 也拿到该路径）
INCLUDEPATH += $$PWD/api

# 界面插件依赖：UiFramework 提供 AppWindow/ViewFactory，Frameless 提供标题栏 API
DEPENDS = UiFramework Frameless

# 权限核心库：QES_PERMISSION_BIND 声明权限点并绑定按钮显隐
INCLUDEPATH += $$G_INC_ROOT/Libs/PermissionCore
LIBS += -lPermissionCore

SOURCES += \
    SettingsListener.cpp \
    SettingsPlugin.cpp \
    SettingsRegistry.cpp \
    PluginParamsPage.cpp

HEADERS += \
    SettingsListener.h \
    SettingsPlugin.h \
    PluginParamsPage.h

# 对外公开头：其它插件据此注册/修改自己的设置页
INC_HEADERS = \
    api\\Settings_global.h \
    api\\SettingsPage.h

DISTFILES += SettingsPlugin.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
