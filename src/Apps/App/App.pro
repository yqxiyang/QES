QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets


# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h \


FORMS += \
    mainwindow.ui

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target



DISTFILES += QESRuntime.json

# ---------- 运行资源同步 ----------
# bin 是与操作系统无关的配置/资源根目录：构建后把源码下的皮肤包同步过去，
# 不需要手工复制。QESRuntime.json 已存在时不动它（保留运行期选择的皮肤）。
win32 {
    QES_STYLE_SRC = $$shell_path($$PWD/style)
    QES_STYLE_DST = $$shell_path($$G_BIN_ROOT/style)
    QMAKE_POST_LINK += $$quote(xcopy /E /Y /I \"$${QES_STYLE_SRC}\" \"$${QES_STYLE_DST}\\ \" $$escape_expand(\n\t))

    !exists($$G_BIN_ROOT/QESRuntime.json) {
        QES_CFG_DST = $$shell_path($$G_BIN_ROOT/QESRuntime.json)
        QMAKE_POST_LINK += $$quote(xcopy /Y \"$$shell_path($$PWD/QESRuntime.json)\" \"$${QES_CFG_DST}\" $$escape_expand(\n\t))
    }
}

unix {
    QES_STYLE_SRC = $$shell_path($$PWD/style)
    QES_STYLE_DST = $$shell_path($$G_BIN_ROOT/style)
    QMAKE_POST_LINK += mkdir -p \"$${QES_STYLE_DST}\" $$escape_expand(\n\t)
    QMAKE_POST_LINK += $$quote(cp -a \"$${QES_STYLE_SRC}/.\" \"$${QES_STYLE_DST}/\" $$escape_expand(\n\t))

    !exists($$G_BIN_ROOT/QESRuntime.json) {
        QES_CFG_DST = $$shell_path($$G_BIN_ROOT/QESRuntime.json)
        QMAKE_POST_LINK += $$quote(cp -f \"$$shell_path($$PWD/QESRuntime.json)\" \"$${QES_CFG_DST}\" $$escape_expand(\n\t))
    }
}

