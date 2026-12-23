#-------------------------------------------------
# HighPerformanceNetwork 插件壳
# 只负责装配事件桥；网络实现位于 Libs/HighPerformanceNetwork
#-------------------------------------------------
QT += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = HighPerformanceNetworkPlugin
CONFIG += plugin c++11
DEFINES += QT_DEPRECATED_WARNINGS

# 网络库的公开头与导入库
INCLUDEPATH += $$G_SOURCCE_ROOT/src/Libs/HighPerformanceNetwork/api
LIBS += -lHighPerformanceNetwork -lTinyLog


DEPENDS += SettingPlugin UiFramework

# 设置页：SettingsPlugin 提供 SettingsRegistry（动态注册/移除设置页），
# UiFramework 提供 ViewFactory 基类
DEPENDS = SettingsPlugin UiFramework

SOURCES += \
    HighPerformanceNetworkBridge.cpp \
    HighPerformanceNetworkPlugin.cpp \
    NetworkSettingsPage.cpp

HEADERS += \
    HighPerformanceNetworkBridge.h \
    HighPerformanceNetworkPlugin.h \
    NetworkSettingsPage.h

DISTFILES += HighPerformanceNetworkPlugin.json

unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
