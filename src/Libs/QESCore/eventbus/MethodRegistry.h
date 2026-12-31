#pragma once
#ifndef METHODREGISTRY_H
#define METHODREGISTRY_H
#include <type_traits>
#include "QESCore_global.h"
#include "FunctionTraits.h"
#include "MethodHelper.h"
#include "RouteKey.h"
#include "BusEvent.h"
#include "Reflection.h"
#include "ClassRegistry.h"
#include <atomic>
#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include "QES_PP.h"
namespace QES {
struct HandlerBase;

namespace detail {
class HandlerSlot;
}



struct QESCORE_EXPORT FuncRegistry
{


    ~FuncRegistry();
    static FuncRegistry *instance();

    // 注册接口：同一个路由键允许多个处理器（同名不同参不会互相覆盖）
    void add(const RouteToken& token, HandlerBase* pWrapper);
    void add(const RouteKey& key, HandlerBase* pWrapper);

    // 数字路由用于发布热路径；RouteKey 入口保留给动态调用与诊断。
    std::vector<HandlerBase*> find(RouteId routeId) const;
    std::vector<HandlerBase*> find(const RouteKey& key) const;

    /// 内部派发快照：共享控制块，handler 本体由 HandlerSlot 独立关闭。
    std::vector<std::shared_ptr<detail::HandlerSlot> > handlerSlots(RouteId routeId) const;
    std::uint64_t handlerGeneration() const;

    // 按事件名取全部处理器：同名的不同参数签名会一起返回，用于日志与自检
    std::vector<HandlerBase*> findByName(const std::string& name) const;

    /**
     * @brief 属于某个类的处理器描述："事件名(签名)"
     * @param classKey typeid(T).name()，即 HandlerBase::classKey()
     * @note 阶段 3：供 Reflection::handlersOf() 做"类型 + 处理器"的 join
     */
    std::vector<std::string> handlersOf(const std::string& classKey) const;

    bool contains(const RouteKey& key) const;

    /**
     * @brief 按事件名 + 处理器指针退订
     * @return 找到并摘除返回 true；同时释放该包装器
     * @note 事件名相同但签名不同的处理器不会被误删，按指针精确匹配
     */
    bool remove(const std::string& name, HandlerBase* pWrapper);

    /// 按事件名退订全部处理器（同名不同参一起删），返回删除数量
    std::size_t removeAll(const std::string& name);

    std::size_t size() const;

    // 程序退出调用，统一释放所有包装器
    void clear();

private:
    struct HandlerBucket
    {
        RouteKey key;
        std::vector<std::shared_ptr<detail::HandlerSlot> > handlers;
    };

    FuncRegistry() : generation(1) {}
    std::vector<HandlerBucket> table;
    mutable std::mutex mtx;
    std::atomic<std::uint64_t> generation;
    FuncRegistry(const FuncRegistry&) = delete;
    FuncRegistry& operator=(const FuncRegistry&) = delete;
};






class MethodRegistry
{
public:
    /**
     * @brief 注册处理器
     * @return 新创建的包装器指针（可作为退订句柄），失败返回 NULL
     * @note ON 宏忽略返回值；运行时订阅用 subscribe() 拿句柄
     */
    template<typename Method>
    HandlerBase* reg(const std::string& name, Method method)
    {
        typedef FunctionTraits<Method> Traits;
        typedef typename Traits::ArgsTuple ArgsTuple;

        HandlerBase* reg = regImpl(
            name,
            method,
            std::integral_constant<bool, Traits::isMember>());

        // 与 PB 共用进程内 RouteId，签名仍按 decay 后的 tuple 生成。
        FuncRegistry::instance()->add(makeRouteToken<ArgsTuple>(name), reg);
        return reg;
    }

    /**
     * @brief 按事件名 + 包装器指针退订
     * @return 退订成功返回 true
     */
    bool unreg(const std::string& name, HandlerBase* handler)
    {
        return FuncRegistry::instance()->remove(name, handler);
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


/**
 * @brief 运行时订阅（不依赖 ON 宏）
 *
 * @param eventName 事件名
 * @param method    成员函数指针（如 &MyClass::onData）或自由函数指针；
 *                  捕获列表为空的 lambda 请写成 +[](int v){...} 转成函数指针
 * @return 退订句柄（HandlerBase*），配合 unsubscribe() 使用
 * @note 成员函数处理器会对"所有可 dynamic_cast 到其所属类"的订阅者生效，
 *       与 ON 注册的语义一致；需要按实例定向请用 Publisher::postTo()。
 */
template <typename Method>
inline HandlerBase* subscribe(const std::string& eventName, Method method)
{
    MethodRegistry registry;
    return registry.reg(eventName, method);
}

/**
 * @brief 运行时退订（对应 subscribe()），同时释放包装器
 * @return 退订成功返回 true
 */
inline bool unsubscribe(const std::string& eventName, HandlerBase* handler)
{
    MethodRegistry registry;
    return registry.unreg(eventName, handler);
}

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

// 未写 QES_CLASS(ClassName) 的类在使用 ON / PB 时会解析到这个全局兜底类型，
// 由 ON/PB 内的 static_assert 给出明确诊断，而不是 "QesSelfClass 未声明"。
struct QesSelfClass
{
    static constexpr bool qesClassDeclared = false;
};

// =====================================================
// QES_CLASS —— 声明类的自身类型与反射类名（跨平台统一入口，使用 ON/PB 必须写）
//
// 1. GCC / Clang 按 ISO C++ 要求取非静态成员函数地址时必须显式限定为
//    &ClassName::member（MSVC 放宽为 &member，会在 GCC 上报
//    "ISO C++ forbids taking the address of a bound member function"）。
//    在每个含 PB/ON 的类体开头写一次 QES_CLASS(ClassName)，ON/PB 内部
//    即自动使用 &QesSelfClass::...，三端编译器均合规。
// 2. qesClassDeclared = true 供 ON/PB 的 static_assert 校验：漏写 QES_CLASS
//    会在编译期直接报错；qesClassName() 返回未经 name mangling 的源码类名。
// 3. ON / PB 的静态注册器用 qesClassName() 把类型登记进 Reflection，
//    使 findByName("ClassName") / findClass(...) 可直接按源码类名命中；
//    不依赖 C++17 inline 变量，MSVC2017 / GCC / Clang 全兼容。
//
// 约束：必须写在类体开头（#ClassName 即展示名），每个类只写一次。
// =====================================================
#define QES_CLASS(ClassName)                                        \
    static_assert(std::is_class<ClassName>::value,                  \
                  "QES_CLASS(ClassName) requires a class type");    \
    typedef ClassName QesSelfClass;                                 \
    static constexpr bool qesClassDeclared = true;                  \
    static const char* qesClassName() { return #ClassName; }

// =====================================================
// ON —— 在类体内声明"订阅某个事件"
//
// 直接写在头文件的类定义里，不需要再到 .cpp 里补一行：
//
//   class MyWidget : public QWidget, public QES::Module {
//       QES_CLASS(MyWidget);
//       ON(dataChanged, onDataChanged);
//       void onDataChanged(int count);
//   };
//
// 宏生成三样东西：
//   1. QesSubscribe_<事件名>：内省类型，含 event()（事件名）；
//   2. _qes_on_register_<N>：注册器，其 ctor 里把处理器写入 FuncRegistry；
//   3. 同一次注册里还把"某类的订阅事件"登记进 BusEventRegistry，
//      形成可查询的订阅侧事件清单（类名 / 事件名 / 参数签名 / 文件:行）。
//      引用 Singleton<_qes_on_register_<N>>::_instance 让它在静态初始化期
//      实例化一次，从而"整个进程只注册一次、且先于 main 执行"。
//
// 关于位置（参考 Fusion 框架 Q_SUBEVENT 的延迟求值）：
//   - `&QesSelfClass::method` 与 `decltype(...)` 都写在**静态成员函数体**里。
//     函数体属于"完整类上下文"(complete-class context)，可以看到后面才
//     声明的成员函数，因此 ON 可以写在类体任意位置，包括所有成员函数
//     声明之前；显式类名限定满足 GCC / Clang 的 ISO C++ 检查。
//   - 代价：`QesSubscribe_<事件名>::args` 这个编译期参数表不再存在。
//     需要参数签名时用运行时的 FuncRegistry：
//     `FuncRegistry::instance()->findByName("dataChanged")` 返回的处理器
//     所在 RouteKey 已带签名（typeid(tuple<decay 后参数...>).name()）。
//
// 说明：
//   - 注册时机是该类的静态初始化，纯静态处理器同样会被注册。
//   - 成员函数指针不要带 &，宏内部已经取址。
// =====================================================
#define QES_ON_IMPL(eventName, method, N)                                  \
    struct QES_METHOD_CONCAT(QesSubscribe_, eventName)                      \
    {                                                                       \
        static const char* event() { return #eventName; }                    \
    };                                                                      \
    /* 注册逻辑放在外层类的静态成员函数里：嵌套注册器的 ctor 不属于外层   \
       类的成员函数上下文，在里面写 &method 取成员函数地址会被 Clang 等   \
       严格前端拒绝（必须显式限定类名）；静态成员函数体内则合法，且仍是   \
       完整类上下文，可以看到后面才声明的成员函数 */                       \
    static void QES_METHOD_CONCAT(_qes_on_register_impl_, N)()              \
    {                                                                       \
        static_assert(QesSelfClass::qesClassDeclared,                       \
                      "QES_CLASS(ClassName) is required before ON/PB");     \
        (QES::MethodRegistry().reg(#eventName,                              \
                                   &QesSelfClass::method), true);           \
        QES::BusEventRegistry::instance()->add(                             \
            QES::makeBusEvent(&QesSelfClass::method, #eventName,            \
                              QES::BusEventSubscribe, __FILE__, __LINE__)); \
        /* 反射：以 QES_CLASS 声明的源码类名登记所属类，                   \
           不写 REG 也能被 Reflection::findClass("ClassName") 查到 */        \
        QES::fwdetail::Reflection::instance()->add(                         \
            QES::fwdetail::makeTypeInfo<QesSelfClass>(                      \
                QesSelfClass::qesClassName(), __FILE__, __LINE__));         \
    }                                                                       \
    struct  QES_METHOD_CONCAT(_qes_on_register_, N)                         \
    {                                                                       \
        QES_METHOD_CONCAT(_qes_on_register_, N) ()                          \
            {                                                               \
            QES_METHOD_CONCAT(_qes_on_register_impl_, N)();                 \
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
//       PB(finished);   // 空参数列表：仅通知、不携带数据
//   };
//
// 宏生成四样东西：
//   1. QesPublish_<事件名>：内省类型，含 event() 与 args（参数 tuple）；
//   2. post_<事件名>(...)：投递事件；
//   3. invoke_<事件名>(...)：投递并取返回值；
//   4. _qes_pub_register_<N>：静态初始化期把"某类发布了某事件"登记进
//      BusEventRegistry，与 ON 登记一起构成完整的事件清单，供签名自检。
// =====================================================
#define PB(eventName, ...)                                                  \
    QES_PP_EXPAND(QES_PP_CAT(QES_PB_SELECT_, QES_PP_IS_EMPTY(__VA_ARGS__))  \
        (eventName, __COUNTER__, __VA_ARGS__))

#define QES_PB_SELECT_0(eventName, N, ...) QES_PB_IMPL(eventName, N, __VA_ARGS__)

// 空参数列表：post_/invoke_ 均为无参函数
#define QES_PB_SELECT_1(eventName, N, ...) QES_PB_IMPL_NOARGS(eventName, N)

#define QES_PB_IMPL(eventName, N, ...)                                       \
    struct QES_METHOD_CONCAT(QesPublish_, eventName)                         \
    {                                                                        \
        using args = std::tuple<__VA_ARGS__>;                                \
        static const char* event() { return #eventName; }                    \
        static const QES::RouteToken& route()                                \
        {                                                                    \
            static const QES::RouteToken value =                             \
                QES::makeRouteToken<args>(#eventName);                       \
            return value;                                                    \
        }                                                                    \
    };                                                                       \
    void post_##eventName(                                                   \
        QES_PP_FOR_EACH_I(QES_PB_PARAM, _, __VA_ARGS__)                      \
    )                                                                        \
    {                                                                        \
        postEvent(QES_METHOD_CONCAT(QesPublish_, eventName)::route(),        \
                  QES_PP_FOR_EACH_I(QES_PB_ARG, _, __VA_ARGS__));            \
    }                                                                        \
    QES::AnyType invoke_##eventName(                                         \
        QES_PP_FOR_EACH_I(QES_PB_PARAM, _, __VA_ARGS__)                      \
    )                                                                        \
    {                                                                        \
        return invokeEvent(QES_METHOD_CONCAT(QesPublish_, eventName)::route(),\
                           QES_PP_FOR_EACH_I(QES_PB_ARG, _, __VA_ARGS__));   \
    }                                                                        \
    QES::AnyType call_##eventName(                                         \
        QES_PP_FOR_EACH_I(QES_PB_PARAM, _, __VA_ARGS__)                      \
    )                                                                        \
    {                                                                        \
        return invokeDirect(QES_METHOD_CONCAT(QesPublish_, eventName)::route(),\
                           QES_PP_FOR_EACH_I(QES_PB_ARG, _, __VA_ARGS__));   \
    }                                                                        \
    QES_PB_REGISTER(eventName, N)

// 无参数事件：post_/invoke_ 无参，args 为空 tuple
#define QES_PB_IMPL_NOARGS(eventName, N)                                     \
    struct QES_METHOD_CONCAT(QesPublish_, eventName)                         \
    {                                                                        \
        using args = std::tuple<>;                                           \
        static const char* event() { return #eventName; }                    \
        static const QES::RouteToken& route()                                \
        {                                                                    \
            static const QES::RouteToken value =                             \
                QES::makeRouteToken<args>(#eventName);                       \
            return value;                                                    \
        }                                                                    \
    };                                                                       \
    void post_##eventName()                                                  \
    {                                                                        \
        postEvent(QES_METHOD_CONCAT(QesPublish_, eventName)::route());       \
    }                                                                        \
    QES::AnyType invoke_##eventName()                                        \
    {                                                                        \
        return invokeEvent(QES_METHOD_CONCAT(QesPublish_, eventName)::route());\
    }                                                                        \
    QES::AnyType call_##eventName()                                        \
    {                                                                        \
        return invokeDirect(QES_METHOD_CONCAT(QesPublish_, eventName)::route());\
    }                                                                        \
    QES_PB_REGISTER(eventName, N)

// 静态注册器：有参/无参两种 PB 共用
// 与 ON 同理：成员函数地址在外层类静态成员函数体内显式限定取址
// （&QesSelfClass::post_##eventName），嵌套注册器 ctor 只负责调用
#define QES_PB_REGISTER(eventName, N)                                        \
    static void QES_METHOD_CONCAT(_qes_pub_register_impl_, N)()              \
    {                                                                        \
        static_assert(QesSelfClass::qesClassDeclared,                        \
                      "QES_CLASS(ClassName) is required before ON/PB");      \
        QES::BusEventRegistry::instance()->add(                              \
            QES::makeBusEvent(&QesSelfClass::post_##eventName, #eventName,   \
                              QES::BusEventPublish, __FILE__, __LINE__));    \
        /* 反射：以 QES_CLASS 声明的源码类名登记所属类 */                   \
        QES::fwdetail::Reflection::instance()->add(                          \
            QES::fwdetail::makeTypeInfo<QesSelfClass>(                       \
                QesSelfClass::qesClassName(), __FILE__, __LINE__));          \
    }                                                                        \
    struct QES_METHOD_CONCAT(_qes_pub_register_, N)                          \
    {                                                                        \
        QES_METHOD_CONCAT(_qes_pub_register_, N) ()                          \
            {                                                               \
            QES_METHOD_CONCAT(_qes_pub_register_impl_, N)();                 \
            Singleton<QES_METHOD_CONCAT(_qes_pub_register_, N)>::_instance;  \
            }                                                               \
    };

#endif // METHODREGISTRY_H
