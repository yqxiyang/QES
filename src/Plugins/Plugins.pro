TEMPLATE = subdirs

system('echo include($$PWD/../../global.pri)  > $$PWD/.qmake.conf')
system('echo CONFIG += plugin_build  >> $$PWD/.qmake.conf')


SUBDIRS += \
    General \
    Business

# 构建顺序必须与插件 json 的 depends 一致：
# UiFramework 是全部界面插件的基础，先进 General 构建完成，
# 再构建依赖它的 Business。
# TestPlugins 为本地测试插件，不入库；仅当本地存在工程文件时才参与构建，
# 保证全新检出（无该目录）时 qmake 不报 Cannot find file。
exists($$PWD/TestPlugins/TestPlugins.pro): SUBDIRS += TestPlugins
Business.depends    += General
