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

SOURCES += \
    HighPerformanceNetworkBridge.cpp \
    HighPerformanceNetworkPlugin.cpp

HEADERS += \
    HighPerformanceNetworkBridge.h \
    HighPerformanceNetworkPlugin.h

DISTFILES += HighPerformanceNetworkPlugin.json

unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
