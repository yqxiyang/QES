TEMPLATE = subdirs

SUBDIRS += \
    Apps \
    Plugins \
    Libs

    Apps.depends += Libs
    Plugins.depends += Libs

