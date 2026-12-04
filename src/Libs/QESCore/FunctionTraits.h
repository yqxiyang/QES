#ifndef FUNCTIONTRAITS_H
#define FUNCTIONTRAITS_H

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "AnyType.h"

namespace QES {

/// 标记：非成员函数对应的类类型占位
struct NoClassType {};

/**
 * @brief FunctionTraits：函数萃取模板，提取函数的【是否成员、是否const、类类型、返回值、参数包】
 * @tparam T 函数指针类型（普通函数 / 成员函数 / const成员函数）
 */
template<typename T>
struct FunctionTraits;

/**
 * @brief 普通全局/静态函数 特化
 * @tparam R 返回值类型
 * @tparam Args 参数包
 */
template<typename R, typename... Args>
struct FunctionTraits<R (*)(Args...)>
{
    static const bool isMember = false;    ///< 是否成员函数：否
    static const bool isConst  = false;    ///< 是否const成员：否
    typedef NoClassType ClassType;         ///< 无所属类，占位标记
    typedef /*R*/ AnyType ReturnType;                  ///< 返回值类型
    typedef std::tuple<Args...> ArgsTuple;///< 参数打包为tuple
};

/**
 * @brief 非const成员函数 特化
 * @tparam C 所属类
 * @tparam R 返回值
 * @tparam Args 参数包
 */
template<typename C, typename R, typename... Args>
struct FunctionTraits<R (C::*)(Args...)>
{
    static const bool isMember = true;
    static const bool isConst  = false;
    typedef C ClassType;
    //    typedef R ReturnType;
    typedef AnyType ReturnType;
    typedef std::tuple<Args...> ArgsTuple;
};

/**
 * @brief const成员函数 特化
 * @tparam C 所属类
 * @tparam R 返回值
 * @tparam Args 参数包
 */
template<typename C, typename R, typename... Args>
struct FunctionTraits<R (C::*)(Args...) const>
{
    static const bool isMember = true;
    static const bool isConst  = true;
    typedef C ClassType;
//    typedef R ReturnType;
    typedef AnyType ReturnType;
    typedef std::tuple<Args...> ArgsTuple;
};

#if __cplusplus >= 201703L
// ------------------------------ C++17 分支：使用标准库 index_sequence ------------------------------
template<std::size_t... Is>
using IndexSeq = std::index_sequence<Is...>;

/// 与 C++11 手写版保持一致，同样提供 ::type，
/// 否则 apply 里的 MakeIndexSeq<N>::type 在标准库版本上没有该成员
template<std::size_t N>
struct MakeIndexSeq
{
    typedef std::make_index_sequence<N> type;
};


#else
// ------------------------------ C++11 分支：手写IndexSeq ------------------------------
template<std::size_t... Is>
struct IndexSeq {};

template<std::size_t N, std::size_t... Is>
struct MakeIndexSeq
    : MakeIndexSeq<N - 1, N - 1, Is...>
{};

template<std::size_t... Is>
struct MakeIndexSeq<0, Is...>
{
    typedef IndexSeq<Is...> type;
};
#endif

/**
 * @brief apply_impl：tuple展开实现，用下标序列逐个取出参数转发给可调用对象
 * @tparam F 可调用对象类型
 * @tparam Tuple tuple参数容器
 * @tparam Is 编译下标序列
 * @param f 待调用对象
 * @param t 参数tuple
 * @return 函数调用结果
 */
template<typename F, typename Tuple, std::size_t... Is>
auto apply_impl(F&& f, Tuple&& t, IndexSeq<Is...>)
    -> decltype(std::forward<F>(f)(std::get<Is>(std::forward<Tuple>(t))...))
{
    return std::forward<F>(f)(std::get<Is>(std::forward<Tuple>(t))...);
}

/**
 * @brief applyTuple：对外接口，自动推导tuple长度并生成下标序列，展开tuple调用
 * @tparam F 可调用对象
 * @tparam Tuple 参数tuple
 * @param f 可调用对象
 * @param t 参数tuple
 * @return 函数返回值
 * @note 命名为 applyTuple 而非 apply，避免 C++17 下与 std::apply 经 ADL 产生重载歧义
 */
template<typename F, typename Tuple>
auto applyTuple(F&& f, Tuple&& t)
    -> decltype(apply_impl(
        std::forward<F>(f),
        std::forward<Tuple>(t),
        typename MakeIndexSeq<std::tuple_size<typename std::decay<Tuple>::type>::value>::type{} ))
{
    using Seq = typename MakeIndexSeq<std::tuple_size<typename std::decay<Tuple>::type>::value>::type;
    return apply_impl(std::forward<F>(f), std::forward<Tuple>(t), Seq{});
}

} // namespace QES

#endif // FUNCTIONTRAITS_H
