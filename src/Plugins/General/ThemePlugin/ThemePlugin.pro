#-------------------------------------------------
# ThemePlugin - 换肤插件
# 标题栏下拉切换皮肤，皮肤列表来自 <bin>/style/qss
#-------------------------------------------------
QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = ThemePlugin
CONFIG += plugin c++11
DEFINES += QT_DEPRECATED_WARNINGS

# 界面插件依赖：UiFramework 提供 AppWindow/监听器，Frameless 提供标题栏 API
DEPENDS = UiFramework Frameless

# 权限核心库：QES_PERMISSION_BIND 声明权限点并绑定按钮显隐
INCLUDEPATH += $$G_INC_ROOT/Libs/PermissionCore
LIBS += -lPermissionCore

SOURCES += \
    ThemeListener.cpp \
    ThemePlugin.cpp

HEADERS += \
    ThemeListener.h \
    ThemePlugin.h

DISTFILES += ThemePlugin.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target

# ---------- 皮肤资源 ----------
# style/ 下整套皮肤包作为 qrc 资源编译进插件；启动时由 QssFileMonitor
# 按 RuntimeConfig::runtimeRoot() 释放到 <运行根>/style，适配 Launcher 的 workspace。
RESOURCES += style/style.qrc
