QT += core
QT -= gui widgets

TEMPLATE = lib
TARGET = CoreBenchmarkPlugin
CONFIG += plugin dll
DEFINES += CORE_BENCHMARK_PLUGIN_LIBRARY

CONFIG(release, debug|release) {
    BENCHMARK_MODE = release
} else {
    BENCHMARK_MODE = debug
}
BENCHMARK_DLL_DIR = $$G_BIN_OS_DESTDIR/$$BENCHMARK_MODE/benchmark-plugins
!exists($$BENCHMARK_DLL_DIR) {
    mkpath($$BENCHMARK_DLL_DIR)
}
win32 {
    QMAKE_POST_LINK += $$quote(xcopy /Y /F /R \"$$G_BIN_OS_DESTDIR/$$BENCHMARK_MODE/$${TARGET}.dll\" \"$$BENCHMARK_DLL_DIR\\\" $$escape_expand(\n\t))
}

SOURCES += CoreBenchmarkPlugin.cpp
HEADERS += \
    CoreBenchmarkPlugin.h \
    CoreBenchmarkPluginApi.h
DISTFILES += CoreBenchmarkPlugin.json
