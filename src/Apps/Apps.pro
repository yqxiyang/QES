TEMPLATE = subdirs


SUBDIRS += App
# Launcher 是纯 Win32 C 程序（Windows.h / CreateProcessW），仅在 Windows 下参与构建
win32 {
    SUBDIRS += Launcher
}



