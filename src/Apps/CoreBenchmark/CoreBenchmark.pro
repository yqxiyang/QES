QT += core
QT -= gui widgets

TEMPLATE = app
TARGET = CoreBenchmark
CONFIG += console
CONFIG -= app_bundle

INCLUDEPATH += $$PWD/../../Libs/QESCore/eventbus

SOURCES += \
    main.cpp \
    CrossBenchmark.cpp \
    CrossThreadBenchmark.cpp \
    CrossDllBenchmark.cpp \
    RouteCorrectness.cpp \
    DispatchLifetime.cpp

HEADERS += \
    CrossBenchmark.h \
    RouteCorrectness.h \
    DispatchLifetime.h
