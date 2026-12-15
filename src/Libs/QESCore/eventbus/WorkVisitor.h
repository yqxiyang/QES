#ifndef WORKVISITOR_H
#define WORKVISITOR_H

#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

#include "FunctionTraits.h"
#include "MethodHelper.h"

namespace QES {

/**
 * @brief WorkVisitor 访问器：封装调用参数，和Base的accept配合完成反射调用
 * @tparam R 返回值类型
 * @tparam Args 参数包
 */
template<
    typename R,
    typename... Args>
struct WorkVisitor
{

    using ParamsTuple = std::tuple<typename std::decay<Args>::type...>;
    ParamsTuple params; ///< 缓存待传入的参数
    using Decayed = ICallable<R,typename std::decay<Args>::type...> ;

    /// 构造：传入打包好的参数tuple
    explicit WorkVisitor(ParamsTuple tp) : params(std::move(tp)) {}

    /**
     * @brief MemberCaller 成员函数调用代理
     */
    struct MemberCaller
    {
        HandlerBase* callable;
        Subscriber* target;
        MemberCaller(HandlerBase* c, Subscriber* t) : callable(c), target(t) {}

        /**
         * @brief 被apply展开后执行invoke
         */
        template<typename... Vs>
        R operator()(Vs&&... vs) const
        {
            Decayed* typed = dynamic_cast<Decayed*>(callable);
            if (!typed)
                throw std::runtime_error("Callable signature mismatch");
            return typed->invoke(target, std::forward<Vs>(vs)...);
        }
    };

    /**
     * @brief StaticCaller 静态函数调用代理
     */
    struct StaticCaller
    {
        HandlerBase* callable;
        explicit StaticCaller(HandlerBase* c) : callable(c) {}
        template<typename... Vs>
        R operator()(Vs&&... vs) const
        {
            Decayed* typed = dynamic_cast<Decayed*>(callable);
            if (!typed)
            {
                throw std::runtime_error("Callable signature mismatch");
            }
            return typed->invoke(nullptr, std::forward<Vs>(vs)...);
        }
    };

    /**
     * @brief 重载()：成员函数分支，accept回调入口
     */
    template<typename Target>
    R operator()(HandlerBase* callable, Target* target)
    {
        if (!target)
            throw std::invalid_argument("Target object is null");
        MemberCaller caller(callable, static_cast<Subscriber*>(target));
        return applyTuple(caller, params);
    }

    /**
     * @brief 重载()：静态函数分支，accept回调入口
     */
    R operator()(HandlerBase* callable)
    {
        StaticCaller caller(callable);
        return applyTuple(caller, params);
    }
};

} // namespace QES

#endif // WORKVISITOR_H
