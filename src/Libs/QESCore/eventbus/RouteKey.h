#ifndef ROUTEKEY_H
#define ROUTEKEY_H

#include "QESCore_global.h"

#include <cstdint>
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

class RouteKey;

typedef std::uint32_t RouteId;

// 轻量路由句柄：描述指针由进程存续的 RouteRegistry 持有。
struct RouteToken
{
    RouteToken() : id(0), descriptor(nullptr) {}
    RouteToken(RouteId routeId, const RouteKey* routeKey)
        : id(routeId), descriptor(routeKey) {}

    bool valid() const { return id != 0 && descriptor != nullptr; }

    RouteId id;
    const RouteKey* descriptor;
};

/**
 * @brief 事件路由键：事件名 + 参数类型签名
 *
 * 同名事件只要参数列表不同就是两个彼此独立的路由键，不会互相串台。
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

    template<typename Tuple>
    static std::string signature()
    {
        return typeid(typename DecayTuple<Tuple>::type).name();
    }

    /// 由"事件名 + 参数 tuple 类型"构造路由键（内部自动 decay 归一化）
    template<typename Tuple>
    static RouteKey make(const std::string& name)
    {
        return RouteKey(name, signature<Tuple>());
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
    std::string m_name;
    std::string m_signature;
};

class QESCORE_EXPORT RouteRegistry
{
public:
    static RouteRegistry* instance();

    RouteToken intern(const std::string& name, const std::string& signature);
    RouteToken intern(const RouteKey& key);
    RouteToken find(const RouteKey& key) const;

private:
    RouteRegistry();
    ~RouteRegistry();

    struct Private;
    Private* d;

    RouteRegistry(const RouteRegistry&) = delete;
    RouteRegistry& operator=(const RouteRegistry&) = delete;
};

template<typename Tuple>
RouteToken makeRouteToken(const std::string& name)
{
    return RouteRegistry::instance()->intern(name, RouteKey::signature<Tuple>());
}

} // namespace QES

#endif // ROUTEKEY_H
