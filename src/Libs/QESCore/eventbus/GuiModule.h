#ifndef QES_GUIMODULE_H
#define QES_GUIMODULE_H
#include "Module.h"

namespace QES {

/**
 * @brief 界面类基类：handler 自动在 GUI 线程执行，可直接操作 Widget
 * @note 析构前必须先 shutdown()；主线程总线常驻，不 acquire/release。
 */
class QESCORE_EXPORT GuiModule : public Module
{
public:
    GuiModule();
    ~GuiModule() override;

    GuiModule(const GuiModule&) = delete;
    GuiModule& operator=(const GuiModule&) = delete;
};

} // namespace QES
#endif // QES_GUIMODULE_H
