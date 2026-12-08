TEMPLATE = subdirs

system('echo include($$PWD/../../global.pri)  > $$PWD/.qmake.conf')
system('echo CONFIG += plugin_build  >> $$PWD/.qmake.conf')


SUBDIRS += \
    MultiplexSerialPort \
    Plugin1 \
    Plugin2 \
    UiFramework \
    UiDemo \
    Frameless \
    TrayPlugin

UiDemo.depends += UiFramework
Frameless.depends += UiFramework
TrayPlugin.depends += UiFramework


