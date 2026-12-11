TEMPLATE = subdirs

system('echo include($$PWD/../../global.pri)  > $$PWD/.qmake.conf')
system('echo CONFIG += plugin_build  >> $$PWD/.qmake.conf')


SUBDIRS += \
    Business \
    General \
    TestPlugins


UiDemo.depends += UiFramework
Frameless.depends += UiFramework


