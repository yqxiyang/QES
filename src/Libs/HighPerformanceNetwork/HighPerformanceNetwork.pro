#-------------------------------------------------
# HighPerformanceNetwork - 高性能可扩展网络通信库
# 库只提供网络能力，与插件壳分离（同 TinyLog 的拆分方式）
#-------------------------------------------------
QT += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = HighPerformanceNetwork
CONFIG += c++11 comm_build
DEFINES += HPN_LIBRARY QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/api

SOURCES += \
    HttpConfigWidget.cpp \
    HttpServiceTransport.cpp \
    INetworkConfigWidget.cpp \
    NetworkManager.cpp \
    TcpClientConfigWidget.cpp \
    TcpClientTransport.cpp \
    TcpServerConfigWidget.cpp \
    TcpServerTransport.cpp \
    TransportRegistry.cpp \
    UdpConfigWidget.cpp \
    UdpTransport.cpp

HEADERS += \
    HttpConfigWidget.h \
    HttpServiceTransport.h \
    TcpClientConfigWidget.h \
    TcpClientTransport.h \
    TcpServerConfigWidget.h \
    TcpServerTransport.h \
    UdpConfigWidget.h \
    UdpTransport.h

# 对外公开头（拷贝到 include/Libs/HighPerformanceNetwork）
INC_HEADERS = \
    api\\HighPerformanceNetwork_global.h \
    api\\INetworkTransport.h \
    api\\TransportRegistry.h \
    api\\NetworkManager.h \
    api\\INetworkConfigWidget.h


unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
