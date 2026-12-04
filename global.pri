COMPANY_NAME = “MyCompany”
LEGAL_COPYRIGHT = “2025 MyCompany. All rights reserved.”
PRODUCT_FAMILY = “MyProductSuite”


defineReplace(remove_extra_config_parameter) {
    configs = $$1
    debug_and_release_params = # 匹配预选队列
    keys = debug Debug release Release debug_and_release
    for (iter, configs) {
        contains(keys, $$iter) {
            debug_and_release_params += $$iter
        }
    }

    for (iter, debug_and_release_params) {
        configs -= $$iter # 移除预选队列的属性
    }

    configs += $$last(debug_and_release_params) # 添加(保留)预选队列的最后属性

    return($$configs)
}

message(CONFIG: $$CONFIG)
CONFIG += $$remove_extra_config_parameter($$CONFIG)

G_SOURCCE_ROOT = $$PWD/
QMAKEFEATURES += $$PWD/features
G_BIN_ROOT     = $$PWD/bin
G_LIB_ROOT     = $$PWD/lib
G_INC_ROOT     = $$PWD/include
G_3RD_ROOT     = $$PWD/3rd

#CONFIG += c++17
unix:!macx{
# linux only
    G_BIN_OS_DESTDIR =  $$G_BIN_ROOT/linux
    G_LIB_OS_DESTDIR =  $$G_LIB_ROOT/linux
}
win32 {
# windows only
    G_BIN_OS_DESTDIR =  $$G_BIN_ROOT/win
    G_LIB_OS_DESTDIR =  $$G_LIB_ROOT/win
}







