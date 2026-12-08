QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
CONFIG += plugin

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

# 依赖 UiFrameworkPlugin 导出的基础 UI 框架（AppWindow / UiManager / 各区域 Manager / Listener）
INCLUDEPATH += $$PWD/../UiFramework
# UiFrameworkPlugin 的导入库位于 lib/<os>/<mode>/plugins（LIB_DEST 在 .pro 解析后才由 prf 赋值，故直接拼路径）
CONFIG(debug, debug|release) {
    UIPLUGIN_LIB = $$G_LIB_OS_DESTDIR/debug/plugins/UiFramework.lib
} else {
    UIPLUGIN_LIB = $$G_LIB_OS_DESTDIR/release/plugins/UiFramework.lib
}
LIBS += $$UIPLUGIN_LIB

SOURCES += \
    DemoPanel.cpp \
    UiDemoPlugin.cpp

HEADERS += \
    DemoPanel.h \
    UiDemoPlugin.h

DISTFILES += UiDemo.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
