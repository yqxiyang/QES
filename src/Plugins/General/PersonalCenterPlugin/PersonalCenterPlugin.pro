#-------------------------------------------------
# PersonalCenterPlugin - 个人中心插件
# 工具目录首位「个人中心」按钮 + 无边框个人资料对话框
# 查看/修改当前登录用户信息（显示名、描述、密码），
# 通过 PermissionCore 接口读写 Storage 全局数据库。
#-------------------------------------------------
QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = lib
TARGET = PersonalCenterPlugin
CONFIG += plugin c++11
DEFINES += QT_DEPRECATED_WARNINGS
# 导出个人中心扩展字段注册表（其它插件 DEPENDS = PersonalCenterPlugin 后可注册字段）
DEFINES += PERSONALCENTER_LIBRARY

# 界面插件依赖：UiFramework 提供 AppWindow，Frameless 提供标题栏 API
DEPENDS = UiFramework Frameless

# 权限核心库：QES_PERMISSION_BIND 声明权限点并绑定按钮显隐，
# PermissionManager 提供当前用户与 updateUser 命令
INCLUDEPATH += $$G_INC_ROOT/Libs/PermissionCore
LIBS += -lPermissionCore

SOURCES += \
    PersonalCenterPlugin.cpp \
    PersonalCenterListener.cpp \
    PersonalCenterDialog.cpp \
    api/PersonalFieldRegistry.cpp

HEADERS += \
    PersonalCenterPlugin.h \
    PersonalCenterListener.h \
    PersonalCenterDialog.h \
    api/PersonalFieldRegistry.h

DISTFILES += PersonalCenterPlugin.json

unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target
