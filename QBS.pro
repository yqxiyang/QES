TEMPLATE = subdirs
system('echo include(./global.pri)  > $$PWD/.qmake.conf')
system('echo CONFIG +=  comm_build >> $$PWD/.qmake.conf')


SUBDIRS += \
    src

DISTFILES += \
    features/common_base.prf \
    features/comm_build.prf \
    features/plugin_build.prf
