
TEMPLATE = subdirs

SUBDIRS += \
    UiFramework \
    Frameless \
    LogPlugin \
    MultiplexSerialPort \
    HighPerformanceNetworkPlugin \
    ThemePlugin

# 与插件 json depends 对应：Frameless / LogPlugin 依赖 UiFramework
Frameless.depends += UiFramework
LogPlugin.depends += UiFramework
ThemePlugin.depends += Frameless
