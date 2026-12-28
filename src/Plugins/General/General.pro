
TEMPLATE = subdirs

SUBDIRS += \
    UiFramework \
    Frameless \
    LogPlugin \
    MultiplexSerialPort \
    HighPerformanceNetworkPlugin \
    ThemePlugin \
    SettingsPlugin \
    PermissionPlugin \
    PersonalCenterPlugin

# 与插件 json depends 对应：Frameless / LogPlugin 依赖 UiFramework
Frameless.depends += UiFramework
LogPlugin.depends += UiFramework
ThemePlugin.depends += Frameless
SettingsPlugin.depends += Frameless
# HighPerformanceNetworkPlugin 链接 SettingsPlugin / UiFramework，需先构建
HighPerformanceNetworkPlugin.depends += SettingsPlugin UiFramework
# PermissionPlugin 链接 UiFramework（门禁）与 Frameless（无边框界面包装）
PermissionPlugin.depends += UiFramework Frameless
# PersonalCenterPlugin 链接 UiFramework（AppWindow）与 Frameless（标题栏工具目录）
PersonalCenterPlugin.depends += UiFramework Frameless
