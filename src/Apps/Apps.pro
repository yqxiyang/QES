TEMPLATE = subdirs


SUBDIRS += App \
    CoreBenchmark \
    CoreBenchmarkPlugin

CoreBenchmark.depends += CoreBenchmarkPlugin
#    Launcher



