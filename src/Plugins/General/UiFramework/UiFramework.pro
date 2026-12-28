QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
CONFIG += plugin

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

# 本工程同时是"基础 UI 框架"：编译时导出符号，供后续界面插件链接
DEFINES += UIFRAME_LIBRARY

# 目录结构：api/ = 导出接口；src/ = 实现；inc/ = 私有头
# 本插件无编译期插件依赖（DEPENDS 为空）

SOURCES += \
    ActionPool.cpp \
    AppWindow.cpp \
    AppWindowListener.cpp \
    CentralManager.cpp \
    DockManager.cpp \
    MenuManager.cpp \
    StatusBarManager.cpp \
    ToolBarManager.cpp \
    TrayManager.cpp \
    UiExtension.cpp \
    UiFrameworkPlugin.cpp \
    UiManager.cpp \
    ViewFactory.cpp \
    WindowManager.cpp \
    api/ManagerFactoryRegistry.cpp

HEADERS += \
    api/ActionPool.h \
    api/AppWindow.h \
    api/AppWindowListener.h \
    api/CentralManager.h \
    api/DockManager.h \
    api/ManagerFactoryRegistry.h \
    api/MenuManager.h \
    api/StatusBarManager.h \
    api/ToolBarManager.h \
    api/TrayManager.h \
    api/UiExtension.h \
    api/UiFramework_global.h \
    api/UiManager.h \
    api/ViewFactory.h \
    api/WindowManager.h \
    UiFrameworkPlugin.h

DISTFILES += UiFramework.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
