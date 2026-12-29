#ifndef EVENT_H
#define EVENT_H
#include "RouteKey.h"
#include "MethodHelper.h"
#include "WorkVisitor.h"
#include "Subscriber.h"
#include "AnyType.h"

#include <map>
#include <memory>

namespace QES {

class EventBase
{
public:
    EventBase(){}
    virtual ~EventBase() = default;

    virtual AnyType invoke(HandlerBase * base , Subscriber * object) = 0;
    virtual const std::string& eventName() const = 0;

    /// 路由键：事件名 + 参数类型签名，同名不同参的事件互不干扰
    virtual const RouteKey& key() const = 0;

    // 自定义 EventBase 可继续使用动态路由；WorkVisitorEvent 覆盖为常量 ID。
    virtual RouteId routeId() const
    {
        return RouteRegistry::instance()->find(key()).id;
    }

};




template< typename... Args>
class WorkVisitorEvent :public EventBase{
public:
    using ParamsTuple = std::tuple<typename std::decay<Args>::type...>;
    using WorkVisitorType = WorkVisitor<AnyType,Args...> ;
    WorkVisitorEvent(const std::string& name, ParamsTuple params)
        : WorkVisitorEvent(RouteKey::make<ParamsTuple>(name), std::move(params))
    {
    }

    WorkVisitorEvent(const RouteKey& key, ParamsTuple params)
        : m_route(RouteRegistry::instance()->find(key))
        , m_fallbackKey(m_route.valid() ? nullptr : new RouteKey(key))
        , m_params(std::move(params))
    {
    }

    WorkVisitorEvent(const RouteToken& route, ParamsTuple params)
        : m_route(route)
        , m_fallbackKey(route.valid() ? nullptr : new RouteKey())
        , m_params(std::move(params))
    {
    }


    // EventBase interface
public:
    const RouteKey& key() const final override
    {
        return m_route.valid() ? *m_route.descriptor : *m_fallbackKey;
    }

    RouteId routeId() const final override
    {
        return m_route.id;
    }

    const std::string& eventName() const final override
    {
        return key().name();
    }

    AnyType invoke(HandlerBase *base, Subscriber *object) final override
    {
        // 查表失败时 base 为空：安全跳过，绝不能让空指针进到 base->isMember()
        if (!base) {
            return AnyType();
        }

        WorkVisitorType workVisitor(m_params);

        // 静态 / 全局函数没有对象归属：直接在调用线程执行，并保留返回值
        if (!base->isMember()) {
            return workVisitor(base);
        }

        // 成员函数必须绑定订阅者实例
        if (!object) {
            return AnyType();
        }

        return workVisitor(base, object);
    }


private:
    RouteToken m_route;   ///< 数字路由及注册表持有的描述指针
    std::unique_ptr<RouteKey> m_fallbackKey; ///< 未注册动态路由的私有描述
    ParamsTuple m_params; ///< 缓存待传入的参数

};



template< typename ... Args>
std::shared_ptr<EventBase>
makeEvent(const RouteToken& route, Args&&... args)
{
    using ParamsTuple = typename WorkVisitor<AnyType,Args...>::ParamsTuple;
    ParamsTuple params(std::forward<Args>(args)...);
    return std::make_shared<WorkVisitorEvent<Args...> >(route, std::move(params));
}

template< typename ... Args>
std::shared_ptr<EventBase>
makeEvent(const std::string& pubName, Args&&... args)
{
    using ParamsTuple = typename WorkVisitor<AnyType,Args...>::ParamsTuple;

    // 动态字符串只在线程本地按“当前模板签名 + 事件名”缓存 RouteToken。
    // 不同 Args 实例拥有不同缓存，不会把同名不同参的事件合并。
    static thread_local std::map<std::string, RouteToken> routeCache;
    std::map<std::string, RouteToken>::const_iterator it = routeCache.find(pubName);
    if (it != routeCache.end()) {
        ParamsTuple params(std::forward<Args>(args)...);
        return std::make_shared<WorkVisitorEvent<Args...> >(it->second, std::move(params));
    }

    const RouteKey key = RouteKey::make<ParamsTuple>(pubName);
    const RouteToken route = RouteRegistry::instance()->find(key);
    ParamsTuple params(std::forward<Args>(args)...);
    if (route.valid()) {
        it = routeCache.insert(std::make_pair(pubName, route)).first;
        return std::make_shared<WorkVisitorEvent<Args...> >(it->second, std::move(params));
    }

    // 未知动态路由不进入全局或线程缓存，后续注册 handler 后仍可正常命中。
    return std::make_shared<WorkVisitorEvent<Args...> >(key, std::move(params));
}



}





#endif // EVENT_H
