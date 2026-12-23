#ifndef MODULE_H
#define MODULE_H
#include"Publisher.h"
#include"Subscriber.h"
namespace QES {


/**
 * @brief 既能发布又能订阅的组合基类
 *
 * 自身没有状态，只把 Publisher 和 Subscriber 组装到一起；
 * 派生类通过 ON() 声明订阅、PB() 声明发布。
 *
 * @note 生命周期：析构不会自动调用 shutdown()，因为派生类字段此时已销毁，
 *       仅"等排空"无法阻止回调落到已析构成员上。非平凡派生类必须在
 *       自身析构开始前显式调用 shutdown()。
 */
class QESCORE_EXPORT  Module: public Publisher , public Subscriber
{
public:
   explicit Module();
   virtual ~Module();

   /// 订阅状态不可复制：复制会共享同一派发控制块，析构时可能重复关闭
   Module(const Module&) = delete;
   Module& operator=(const Module&) = delete;

protected:
   /// 由框架基类指定总线（ServiceModule/GuiModule 用，不暴露给插件作者）
   explicit Module(EventBus* bus);
};

}
#endif // MODULE_H
