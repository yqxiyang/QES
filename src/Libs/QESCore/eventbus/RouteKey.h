#ifndef ROUTEKEY_H
#define ROUTEKEY_H

#include <string>
#include <tuple>
#include <typeinfo>
#include <utility>

namespace QES {

/**
 * @brief 把 std::tuple<Ts...> 归一化为 std::tuple<decay<Ts>...>
 *
 * 登记侧拿到的是函数原型里的原始参数类型（可能带 const&），
 * 发布侧拿到的是实参 decay 后的类型。两边必须先归一化再取签名，
 * 否则 handler 声明成 const std::string& 时，永远匹配不上发布侧的 std::string。
 */
template<typename Tuple>
struct DecayTuple;

template<typename... Ts>
struct DecayTuple<std::tuple<Ts...> >
{
    typedef std::tuple<typename std::decay<Ts>::type...> type;
};

/**
 * @brief 事件路由键：事件名 + 参数类型签名
 *
 * 同名事件只要参数列表不同就是两个彼此独立的路由键，不会互相串台。
 * 签名由参数 tuple 的 typeid 名字生成：
 *   - 登记侧用 FunctionTraits<Method>::ArgsTuple
 *   - 发布侧用 std::tuple<std::decay<Args>::type...>
 * 两侧会先经 DecayTuple 归一化，因而必然一致。
 */
class RouteKey
{
public:
    RouteKey() = default;

    RouteKey(std::string name, std::string signature)
        : m_name(std::move(name))
        , m_signature(std::move(signature))
    {
    }

    /// 由"事件名 + 参数 tuple 类型"构造路由键（内部自动 decay 归一化）
    template<typename Tuple>
    static RouteKey make(const std::string& name)
    {
        return RouteKey(name, typeid(typename DecayTuple<Tuple>::type).name());
    }

    const std::string& name() const { return m_name; }
    const std::string& signature() const { return m_signature; }

    bool operator<(const RouteKey& rhs) const
    {
        if (m_name != rhs.m_name) {
            return m_name < rhs.m_name;
        }
        return m_signature < rhs.m_signature;
    }

    bool operator==(const RouteKey& rhs) const
    {
        return m_name == rhs.m_name && m_signature == rhs.m_signature;
    }

    bool operator!=(const RouteKey& rhs) const { return !(*this == rhs); }

private:
    std::string m_name;      ///< 事件名，如 "dataChanged"
    std::string m_signature; ///< 参数类型签名，如 typeid(std::tuple<int,int>).name()
};

} // namespace QES

#endif // ROUTEKEY_H
