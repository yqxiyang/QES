#-------------------------------------------------
# ThemePlugin - 换肤插件
# 标题栏下拉切换皮肤，皮肤列表来自 <bin>/style/qss
#-------------------------------------------------
QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = ThemePlugin
CONFIG += plugin c++11
DEFINES += QT_DEPRECATED_WARNINGS

# 界面插件依赖：UiFramework 提供 AppWindow/监听器，Frameless 提供标题栏 API
DEPENDS = UiFramework Frameless

SOURCES += \
    ThemeListener.cpp \
    ThemePlugin.cpp

HEADERS += \
    ThemeListener.h \
    ThemePlugin.h

DISTFILES += ThemePlugin.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
