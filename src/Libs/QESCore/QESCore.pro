
QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
TEMPLATE = lib
DEFINES += QESCORE_LIBRARY

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/eventbus $$PWD/Reflection
# 全局数据库：启动时按 QESRuntime.json 的 database 节点一次性 configure Storage
INCLUDEPATH += $$G_INC_ROOT/Libs/Storage
LIBS += -lStorage

# 权限核心：Application 启动阶段固定初始化（不受插件 enable 配置影响），
# 仅当 QESRuntime.json 的 permissionBypassToken 与数据库加密解锁串一致时才跳过
INCLUDEPATH += $$G_INC_ROOT/Libs/PermissionCore
LIBS += -lPermissionCore

win32 {
    LIBS += -lws2_32
}

INC_HEADERS += \
    QESCore_global.h \
    Plugin.h \
    Application.h\
    ClassRegistry.h \
    RuntimeConfig.h \
    ParamFormat.h \
    QssFileMonitor.h \
    StyleCatalog.h \
    Log.h \
    Reflection/Reflection.h \
    Reflection/TypeInfo.h \
    eventbus/MethodRegistry.h \
    eventbus/BusEvent.h \
    eventbus/EventStatistic.h \
    eventbus/RouteKey.h \
    eventbus/FunctionTraits.h \
    eventbus/MethodHelper.h \
    eventbus/WorkVisitor.h \
    eventbus/Subscriber.h \
    eventbus/Module.h \
    eventbus/ServiceModule.h \
    eventbus/GuiModule.h \
    eventbus/Publisher.h \
    eventbus/Event.h \
    eventbus/AnyType.h \
    eventbus/QES_PP.h

SOURCES += \
    Application.cpp \
    Plugin.cpp \
    QssFileMonitor.cpp \
    eventbus/BusEvent.cpp \
    eventbus/EventStatistic.cpp \
    ClassLoader.cpp \
    eventbus/Event.cpp \
    eventbus/EventBus.cpp \
    eventbus/RouteKey.cpp \
    eventbus/MethodRegistry.cpp \
    eventbus/Module.cpp \
    eventbus/ServiceModule.cpp \
    eventbus/GuiModule.cpp \
    PluginException.cpp \
    PluginLoader.cpp \
    PluginManager.cpp \
    RuntimeConfig.cpp \
    ParamFormat.cpp \
    eventbus/Publisher.cpp \
    eventbus/Subscriber.cpp \
    ClassRegistry.cpp \
    Reflection/Reflection.cpp



# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    QssFileMonitor.h \
    StyleCatalog.h \
    eventbus/EventBus.h \
    eventbus/DispatchLifetime.h \
    Log.h \
    ClassLoader.h \
    PluginException.h \
    PluginLoader.h \
    PluginManager.h \
    RuntimeConfig.h


