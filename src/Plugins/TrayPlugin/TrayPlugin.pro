QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
CONFIG += plugin

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

# 编译期插件依赖：自动导入 UiFramework 的 api/ 头文件路径与 UiFramework.lib
DEPENDS = UiFramework

SOURCES += \
    TrayManager.cpp \
    TrayPlugin.cpp

HEADERS += \
    api/TrayManager.h \
    TrayPlugin.h

DISTFILES += Tray.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
