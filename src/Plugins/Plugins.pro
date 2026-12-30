TEMPLATE = subdirs


# 生成 .qmake.conf
CONF_FILE = $$PWD/.qmake.conf

# 保留字面量 $$，让生成的配置文件自行解析 PWD
DOLLAR = $

# 配置文件内容，每个元素对应一行
CONF_CONTENT += "include($${DOLLAR}$${DOLLAR}PWD/../../global.pri)"
CONF_CONTENT += "CONFIG += plugin_build"

# 写入文件，覆盖原有内容
!write_file($$CONF_FILE, CONF_CONTENT) {
    error("Failed to write $$CONF_FILE")
}

message("Write success: $$CONF_FILE")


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
