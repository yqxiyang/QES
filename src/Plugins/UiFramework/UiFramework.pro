QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
CONFIG += plugin

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# 本工程同时是"基础 UI 框架"：编译时导出符号，供后续界面插件链接
DEFINES += UIFRAME_LIBRARY

SOURCES += \
    ActionConsumer.cpp \
    ActionManager.cpp \
    CentralListener.cpp \
    CentralManager.cpp \
    DockManager.cpp \
    MenuManager.cpp \
    AppWindow.cpp \
    AppWindowListener.cpp \
    StatusBarManager.cpp \
    ToolBarManager.cpp \
    UiManager.cpp \
    UiFrameworkPlugin.cpp \
    ViewFactory.cpp \
    WindowManager.cpp

HEADERS += \
    ActionConsumer.h \
    ActionManager.h \
    CentralListener.h \
    CentralManager.h \
    DockManager.h \
    MenuManager.h \
    AppWindow.h \
    AppWindowListener.h \
    StatusBarManager.h \
    ToolBarManager.h \
    UiFramework_global.h \
    UiManager.h \
    UiFrameworkPlugin.h \
    ViewFactory.h \
    WindowManager.h

DISTFILES += UiFramework.json

# Default rules for deployment.
unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
