
QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
DEFINES += QESCORE_LIBRARY

INCLUDEPATH += private

DEFINES += QT_DEPRECATED_WARNINGS

win32 {
    LIBS += -lws2_32
}

INC_HEADERS += \
    QESCore_global.h \
    Plugin.h \
    Application.h\
    ClassRegistry.h \
    MethodRegistry.h \
    RouteKey.h \
    FunctionTraits.h \
    MethodHelper.h \
    WorkVisitor.h \
    Subscriber.h \
    Module.h \
    Publisher.h \
    Event.h \
    AnyType.h \
    EventBusManager.h \
    QES_PP.h

SOURCES += \
    Application.cpp \
    Plugin.cpp \
    EventBusManager.cpp \
    ClassLoader.cpp \
    Event.cpp \
    EventBus.cpp \
    MethodRegistry.cpp \
    Module.cpp \
    PluginException.cpp \
    PluginLoader.cpp \
    PluginManager.cpp \
    Publisher.cpp \
    SharedPointer.cpp \
    Subscriber.cpp \
    private/CppEventBus.cpp \
    private/QtEventBus.cpp \
    private/Thread.cpp \
    ClassRegistry.cpp



# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    Log.h \
    ClassLoader.h \
    EventBus.h \
    PluginException.h \
    PluginLoader.h \
    PluginManager.h \
    SharedPointer.h \
    private/CppEventBus.h \
    private/QtEventBus.h \
    private/Thread.h


