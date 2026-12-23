QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
CONFIG += plugin

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS FRAMELESS_LIBRARY

INCLUDEPATH += $$PWD/api

# 编译期插件依赖：自动导入 UiFramework 的 api/ 头文件路径与 UiFramework.lib
DEPENDS = UiFramework

# 无边框的 Windows 原生命中测试依赖 user32（窗口样式与消息）与 dwmapi（边框色）
win32: LIBS += -luser32 -ldwmapi

SOURCES += \
    FramelessManager.cpp \
    FramelessPlugin.cpp \
    FramelessWindowHelper.cpp \
    FramelessWidget.cpp \
    FramelessDialog.cpp \
    FramelessMessageBox.cpp \
    TitleBar.cpp

HEADERS += \
    FramelessManager.h \
    FramelessPlugin.h \
    FramelessWindowHelper.h

# 对外公开头：其他插件据此向标题栏挂控件 / 创建无边框窗口与消息框
# 三个窗口类各自独立成文件，FramelessWindow.h 为兼容汇总头
INC_HEADERS = \
    api\\Frameless_global.h \
    api\\TitleBar.h \
    api\\TitleBarProvider.h \
    api\\FramelessWindowOptions.h \
    api\\FramelessWidget.h \
    api\\FramelessDialog.h \
    api\\FramelessMessageBox.h \
    api\\FramelessWindow.h

DISTFILES += Frameless.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
