#include "Module.h"

using namespace QES;

Module::Module()
{
}

Module::Module(EventBus* bus)
    : Subscriber(bus)
{
}

Module::~Module()
{
    // 这里刻意不调用 shutdown()：
    // 走到这里时派生类字段已经销毁，等排空也无法阻止回调落到已析构成员上。
    // 需要提前收尾的派生类必须在自己析构开始前显式调用 shutdown()。
}
