TEMPLATE = subdirs

system('echo include($$PWD/../../global.pri)  > $$PWD/.qmake.conf')
system('echo CONFIG += plugin_build  >> $$PWD/.qmake.conf')


SUBDIRS += \
    General \
    TestPlugins \
    Business

# 构建顺序必须与插件 json 的 depends 一致：
# UiFramework 是全部界面插件的基础，先进 General 构建完成，
# 再构建依赖它的 TestPlugins 与 Business。
TestPlugins.depends += General
Business.depends    += General
