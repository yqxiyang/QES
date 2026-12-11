#-------------------------------------------------
#
# Project created by QtCreator 2021-04-01T09:55:00
#
#-------------------------------------------------
QT     += core concurrent xml

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
win32: QT += winextras
CONFIG   += c++11 comm_build

TEMPLATE = lib


INC_HEADERS = TinyLog.h

SOURCES += TinyLog.cpp \
    LogTips.cpp \
    LogWidget.cpp \
    TinyLogEngine.cpp \
    LogConfigReader.cpp \
    LogTask.cpp

HEADERS += \
    LogTips.h \
    LogWidget.h \
    TinyLogEngine.h \
    LogConfigReader.h \
    LogDefine.h \
    LogTask.h

DEFINES += TINYLOG_LIBRARY



include(LogHistory/LogHistory.pri)

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    res.qrc
