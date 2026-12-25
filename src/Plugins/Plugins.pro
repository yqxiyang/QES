TEMPLATE = subdirs

system('echo include($$PWD/../../global.pri)  > $$PWD/.qmake.conf')
system('echo CONFIG += plugin_build  >> $$PWD/.qmake.conf')


SUBDIRS += \
    General \
    Business \
    TestPlugins

# 构建顺序必须与插件 json 的 depends 一致：
# UiFramework 是全部界面插件的基础，先进 General 构建完成，
# 再构建依赖它的 Business。
# TestPlugins 为本地测试插件，不入库、不参与正式构建。
Business.depends    += General
