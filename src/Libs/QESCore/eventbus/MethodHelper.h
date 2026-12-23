#ifndef METHODHELPER_H
#define METHODHELPER_H

#include <stdexcept>
#include <string>
#include <typeinfo>
#include <tuple>
#include <type_traits>
#include <utility>

#include "AnyType.h"
#include "FunctionTraits.h"
#include "Subscriber.h"

namespace QES {

/**
 * @brief HandlerBase 统一基类，所有函数包装器都继承自它
 * @details 提供accept访问器模式，分离【数据】和【调用逻辑】，适配WorkVisitor
 */
struct HandlerBase
{
    virtual ~HandlerBase() = default;  ///< 虚析构，保证派生类正确释放

    /**
     * @brief 访问器：成员函数调用（传入对象实例指针）
     * @tparam Visitor 访问器类型（WorkVisitor）
     * @tparam Target 目标类
     * @param visitor 访问器
     * @param target 类实例指针
     * @return 调用返回值
     */
    template<typename Visitor, typename Target>
    auto accept(Visitor&& visitor, Target* target)
        -> decltype(std::forward<Visitor>(visitor)(this, target))
    {
        return std::forward<Visitor>(visitor)(this, target);
    }

    /**
     * @brief 访问器：静态函数调用（不需要实例）
     * @tparam Visitor 访问器类型
     * @param visitor 访问器
     * @return 调用返回值
     */
    template<typename Visitor>
    auto accept(Visitor&& visitor)
        -> decltype(std::forward<Visitor>(visitor)(this))
    {
        return std::forward<Visitor>(visitor)(this);
    }


    virtual bool isMember() = 0;

    virtual std::string name() = 0;

    /**
     * @brief 所属类的 typeid 名（阶段 3：反射按类归档处理器）
     * @return 自由函数 / 静态函数返回空串
     */
    virtual const char* classKey() const = 0;

    /**
     * @brief 该处理器能否作用于指定订阅者
     * @param subscriber 订阅者实例，静态处理器可为空
     * @return 匹配返回 true
     * @note 静态处理器返回 true；成员处理器按所属类做 dynamic_cast 判定，
     *       派生类实例也能命中，多重继承下基类偏移由 dynamic_cast 自动修正。
     */
    virtual bool accepts(Subscriber* subscriber) const = 0;

};

/**
 * @brief ICallable 类型化调用接口
 * @tparam R 返回值
 * @tparam Args 参数包
 * @note 用于dynamic_cast做签名匹配，判断包装器是否和访问器签名一致
 */
template<
    typename R,
    typename... Args>
struct ICallable
{
    virtual ~ICallable() = default;
    /**
     * @brief invoke 执行函数
     * @param target 订阅者指针，静态函数传nullptr
     * @param args 参数
     * @return 函数返回值
     */
    virtual R invoke(Subscriber* target, Args... args) = 0;
};

/**
 * @brief MethodHelperImpl 包装器实现基类
 * @tparam Method 原始函数指针类型
 * @tparam Tuple 参数tuple
 * @tparam IsMember 是否成员函数（编译期bool）
 */
template<typename Method, typename Tuple, bool IsMember>
struct MethodHelperImpl;

/**
 * @brief 特化：成员函数包装实现
 * @tparam Method 成员函数指针
 * @tparam Args 参数包
 */
template<typename Method, typename... Args>
struct MethodHelperImpl<Method, std::tuple<Args...>, true>
    : HandlerBase, ICallable<
                typename FunctionTraits<Method>::ReturnType,
                typename std::decay<Args>::type...>
{
    using Traits     = FunctionTraits<Method>;
    using ClassType  = typename Traits::ClassType;
    using ReturnType = typename Traits::ReturnType;

    /// 构造：保存原始成员函数指针
    explicit MethodHelperImpl(Method method) : m_method(method) {}

    /// 成员处理器只对"能被 dynamic_cast 到所属类"的订阅者生效
    bool accepts(Subscriber* subscriber) const override
    {
        return dynamic_cast<ClassType*>(subscriber) != nullptr;
    }

    /**
     * @brief 成员函数调用
     * @param target 订阅者指针
     * @param args 参数
     * @return 函数返回值
     */
    ReturnType invoke(Subscriber* target, typename std::decay<Args>::type... args) override
    {
        // 直接按订阅者类型做 dynamic_cast，
        // 多重继承下（如 Frame : QFrame, Module）的基类偏移由它自动修正
        ClassType* obj = dynamic_cast<ClassType*>(target);
        if (!obj)
            throw std::invalid_argument("Subscriber type mismatch");

        using RT = decltype((obj->*m_method)(std::forward<Args>(args)...));
        return _invoke<RT, Args...>(obj, std::forward<Args>(args)...);
    }

    // 成员函数有返回值
    template<typename R, typename... CallArgs>
    typename std::enable_if<!std::is_void<R>::value, AnyType>::type
    _invoke(ClassType* obj, CallArgs&&... args)
    {
        R res = (obj->*m_method)(std::forward<CallArgs>(args)...);
        return AnyType(res);
    }

    // 成员函数返回 void
    template<typename R, typename... CallArgs>
    typename std::enable_if<std::is_void<R>::value, AnyType>::type
    _invoke(ClassType* obj, CallArgs&&... args)
    {
        (obj->*m_method)(std::forward<CallArgs>(args)...);
        return AnyType();
    }

    Method m_method; ///< 原始成员函数指针
};

/**
 * @brief 特化：静态/全局函数包装实现
 * @tparam Method 函数指针
 * @tparam Args 参数包
 */
template<typename Method, typename... Args>
struct MethodHelperImpl<Method, std::tuple<Args...>, false>
    : HandlerBase, ICallable<
                typename FunctionTraits<Method>::ReturnType,
                       typename std::decay<Args>::type...>
{
    using Traits     = FunctionTraits<Method>;
    using ReturnType = typename Traits::ReturnType;

    explicit MethodHelperImpl(Method method) : m_method(method) {}

    /// 静态处理器不绑定对象，对任何订阅者（以及无订阅者的广播）都成立
    bool accepts(Subscriber*) const override { return true; }

    /**
     * @brief 静态函数调用，target忽略
     */
    ReturnType
    invoke(Subscriber*, typename std::decay<Args>::type... args) override
    {
        using RT = decltype(m_method(std::forward<Args>(args)...));
        return  _invoke<RT,Args...>(std::forward<Args>(args)...);
    }


    template<typename R, typename... CallArgs>
    typename std::enable_if<!std::is_void<R>::value, AnyType>::type
    _invoke( CallArgs&&... args)
    {
        R res = m_method(std::forward<CallArgs>(args)...);
        return AnyType(res);
    }

    // 回调返回 void
    template<typename R, typename... CallArgs>
    typename std::enable_if<std::is_void<R>::value, AnyType>::type
    _invoke( CallArgs&&... args)
    {
        m_method(std::forward<CallArgs>(args)...);
        return AnyType();
    }




    Method m_method; ///< 原始静态函数指针


};

/**
 * @brief MethodHelper 对外统一包装入口
 * @tparam Method 函数指针类型
 * @note 自动萃取函数信息，选择上面的成员/静态实现分支
 */
template<typename Method>
struct MethodHelper
    : MethodHelperImpl<Method,
          typename FunctionTraits<Method>::ArgsTuple,
          FunctionTraits<Method>::isMember>
{

    using BaseType = MethodHelperImpl<Method, typename FunctionTraits<Method>::ArgsTuple, FunctionTraits<Method>::isMember>;
    explicit MethodHelper( const std::string &n, Method method) : BaseType(method),m_name(n) {}
    std::string name() override final{return m_name;}

    bool isMember() override final{return FunctionTraits<Method>::isMember;}

    /**
     * @brief 所属类的 typeid 名，供反射按类归档处理器
     * @return 成员函数返回所属类名；自由函数 / 静态函数返回空串
     */
    const char* classKey() const override final
    {
        return classKeyImpl(
            std::integral_constant<bool, FunctionTraits<Method>::isMember>());
    }

private:
    const char* classKeyImpl(std::true_type) const
    {
        return typeid(typename FunctionTraits<Method>::ClassType).name();
    }

    const char* classKeyImpl(std::false_type) const
    {
        return "";
    }

    std::string m_name;
};

} // namespace QES

#endif // METHODHELPER_H
