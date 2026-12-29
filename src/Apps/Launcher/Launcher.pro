TEMPLATE = app
CONFIG += console release
CONFIG -= app_bundle
CONFIG -= qt comm_build


DESTDIR = $$G_BIN_ROOT

# 源码含中文注释，MSVC 在 936 代码页下需显式按 UTF-8 解析
msvc {
    QMAKE_CFLAGS += /utf-8
}

SOURCES += \
        main.c


