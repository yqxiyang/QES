#pragma once
#ifndef METHODREGISTRY_H
#define METHODREGISTRY_H
#include <type_traits>
#include "QESCore_global.h"
#include "FunctionTraits.h"
#include "MethodHelper.h"
#include "RouteKey.h"
#include "ClassRegistry.h"
#include <string>
#include <map>
#include <vector>
#include <cstddef>
#include <mutex>
#include "QES_PP.h"
namespace QES {
struct HandlerBase;



struct QESCORE_EXPORT FuncRegistry
{


    ~FuncRegistry();
    static FuncRegistry *instance();

    // 注册接口：同一个路由键允许多个处理器（同名不同参不会互相覆盖）
    void add(const RouteKey& key, HandlerBase* pWrapper);

    // 取该路由键下的全部处理器快照（出锁后使用，调用期间可安全增删）
    std::vector<HandlerBase*> find(const RouteKey& key) const;

    // 按事件名取全部处理器：同名的不同参数签名会一起返回，用于日志与自检
    std::vector<HandlerBase*> findByName(const std::string& name) const;

    bool contains(const RouteKey& key) const;

    std::size_t size() const;

    // 程序退出调用，统一释放所有包装器
    void clear();

private:
    FuncRegistry() = default;
    std::map<RouteKey, std::vector<HandlerBase*> > table;
    mutable std::mutex mtx;
    FuncRegistry(const FuncRegistry&) = delete;
    FuncRegistry& operator=(const FuncRegistry&) = delete;
};






class MethodRegistry
{
public:
    template<typename Method>
    void reg(const std::string& name, Method method)
    {
        typedef FunctionTraits<Method> Traits;
        typedef typename Traits::ArgsTuple ArgsTuple;

        HandlerBase* reg = regImpl(
            name,
            method,
            std::integral_constant<bool, Traits::isMember>());

        // 键里带上参数签名：同名不同参的事件互不干扰
        FuncRegistry::instance()->add(RouteKey::make<ArgsTuple>(name), reg);
    }

private:
    // 普通成员函数
    template<typename Method>
    HandlerBase* regImpl(
        const std::string& name,
        Method method,
        std::true_type)
    {
        typedef FunctionTraits<Method> Traits;

        typedef typename Traits::ArgsTuple Tuple;

        // 保存成员函数调用器
        // 调用时需要 HandlerBase* 对象
        return new MethodHelper<Method>(name,method); //用来存储数据
    }

    // 静态成员函数 / 全局函数
    template<typename Method>
    HandlerBase* regImpl(
        const std::string& name,
        Method method,
        std::false_type )
    {
        // 保存普通函数指针调用器
        // 调用时不需要对象
        return new MethodHelper<Method>(name,method);
    }

};


}
template<typename T>
struct Singleton
{
    static T _instance;
    static T *getInstance();
};
template<typename T>
T Singleton<T>::_instance;

template<typename T>
T* Singleton<T>::getInstance()
{
    return &_instance;
}


#define QES_METHOD_CONCAT2(a, b) a##b
#define QES_METHOD_CONCAT(a, b) QES_METHOD_CONCAT2(a, b)

// =====================================================
// ON —— 在类体内声明"订阅某个事件"
//
// 直接写在头文件的类定义里，不需要再到 .cpp 里补一行：
//
//   class MyWidget : public QWidget, public QES::Module {
//       ON(dataChanged, MyWidget::onDataChanged);
//       void onDataChanged(int count);
//   };
//
// 宏生成三样东西：
//   1. QesSubscribe_<事件名>：内省类型，含 event() 与 args（参数 tuple），
//      其他插件靠它就能看到"这个类订阅了什么事件、参数是什么"；
//   2. _qes_on_register_<N>()：真正把处理器写入 FuncRegistry；
//   3. _qes_on_token_<N>：成员令牌，首个实例构造时触发注册，
//      函数内静态保证整个进程只注册一次。
//
// 说明：
//   - 注册时机是该类的第一个实例构造时；纯静态处理器同样需要先有实例存在。
//   - 成员函数指针不要带 &，宏内部已经取址。
//   - ON 必须写在被订阅的成员函数声明之后：宏里用 decltype(&method)
//     生成内省类型，此时成员必须已经声明，否则编译报 "语法错误"。
// =====================================================
#define QES_ON_IMPL(eventName, method, N)                                  \
    struct QES_METHOD_CONCAT(QesSubscribe_, eventName)                      \
    {                                                                       \
        using method_type = decltype(&method);                              \
        using traits      = QES::FunctionTraits<method_type>;               \
        using args        = typename traits::ArgsTuple;                     \
        static const char* event() { return #eventName; }                   \
    };                                                                      \
    struct  QES_METHOD_CONCAT(_qes_on_register_, N)                         \
    {                                                                       \
        QES_METHOD_CONCAT(_qes_on_register_, N) ()                          \
            {                                                               \
            (QES::MethodRegistry().reg(#eventName, &method), true);         \
            Singleton<QES_METHOD_CONCAT(_qes_on_register_, N)>::_instance;  \
            }                                                               \
     };                                                                       \


#define ON(eventName, method) QES_ON_IMPL(eventName, method, __COUNTER__)


#define QES_PB_PARAM(r, data, i, type) \
    QES_PP_COMMA_IF(i) type QES_PP_CAT(arg, i)

#define QES_PB_ARG(r, data, i, type) \
    QES_PP_COMMA_IF(i) QES_PP_CAT(arg, i)

// =====================================================
// PB —— 在类体内声明"发布某个事件"
//
//   class MyWidget : public QWidget, public QES::Module {
//       PB(dataChanged, int, int);
//   };
//
// 宏生成三样东西：
//   1. QesPublish_<事件名>：内省类型，含 event() 与 args（参数 tuple）；
//   2. post_<事件名>(...)：投递事件；
//   3. invoke_<事件名>(...)：投递并取返回值。
// =====================================================
#define PB(eventName, ...)                                                   \
    struct QES_METHOD_CONCAT(QesPublish_, eventName)                         \
    {                                                                        \
        using args = std::tuple<__VA_ARGS__>;                                \
        static const char* event() { return #eventName; }                    \
    };                                                                       \
    void post_##eventName(                                                   \
        QES_PP_FOR_EACH_I(QES_PB_PARAM, _, __VA_ARGS__)                      \
    )                                                                        \
    {                                                                        \
        postEvent(#eventName, QES_PP_FOR_EACH_I(QES_PB_ARG, _, __VA_ARGS__));\
    }                                                                        \
    QES::AnyType invoke_##eventName(                                         \
        QES_PP_FOR_EACH_I(QES_PB_PARAM, _, __VA_ARGS__)                      \
    )                                                                        \
    {                                                                        \
        return invokeEvent(#eventName,                                       \
                           QES_PP_FOR_EACH_I(QES_PB_ARG, _, __VA_ARGS__));   \
    }

#endif // METHODREGISTRY_H
