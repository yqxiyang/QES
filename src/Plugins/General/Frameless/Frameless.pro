QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
CONFIG += plugin

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

# 编译期插件依赖：自动导入 UiFramework 的 api/ 头文件路径与 UiFramework.lib
DEPENDS = UiFramework

# 无边框的 Windows 原生命中测试依赖 user32（窗口样式与消息）
win32: LIBS += -luser32

SOURCES += \
    FramelessManager.cpp \
    FramelessPlugin.cpp \
    FramelessTitleBar.cpp

HEADERS += \
    FramelessManager.h \
    FramelessPlugin.h \
    FramelessTitleBar.h

DISTFILES += Frameless.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
