TEMPLATE = subdirs

# .qmake.conf 路径
CONF_FILE = $$PWD/.qmake.conf

# .qmake.conf 内容
CONF_CONTENT = \
    "include(\$\$PWD/global.pri)" \
    "CONFIG += comm_build"

# 覆盖写入，等价于 echo > 和 echo >>
!write_file($$CONF_FILE, CONF_CONTENT) {
    error("Failed to write $$CONF_FILE")
}

message("Write success: $$CONF_FILE")


SUBDIRS += \
    src

DISTFILES += \
    features/common_base.prf \
    features/comm_build.prf \
    features/plugin_build.prf
