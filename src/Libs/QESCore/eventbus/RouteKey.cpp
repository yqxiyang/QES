#include "RouteKey.h"

#include <map>
#include <mutex>

namespace QES {

struct RouteRegistry::Private
{
    Private() : nextId(1) {}

    std::mutex mtx;
    std::map<RouteKey, RouteId> routes;
    RouteId nextId;
};

RouteRegistry::RouteRegistry()
    : d(new Private())
{
}

RouteRegistry::~RouteRegistry()
{
    delete d;
}

RouteRegistry* RouteRegistry::instance()
{
    // Token 中的描述指针需要覆盖插件卸载和进程退出阶段。
    static RouteRegistry* registry = new RouteRegistry();
    return registry;
}

RouteToken RouteRegistry::intern(const std::string& name, const std::string& signature)
{
    return intern(RouteKey(name, signature));
}

RouteToken RouteRegistry::intern(const RouteKey& key)
{
    std::lock_guard<std::mutex> lock(d->mtx);
    std::map<RouteKey, RouteId>::iterator it = d->routes.find(key);
    if (it == d->routes.end()) {
        const RouteId id = d->nextId++;
        it = d->routes.insert(std::make_pair(key, id)).first;
    }

    // std::map 节点在注册表存续期间稳定，且路由 ID 永不复用。
    return RouteToken(it->second, &it->first);
}

RouteToken RouteRegistry::find(const RouteKey& key) const
{
    std::lock_guard<std::mutex> lock(d->mtx);
    std::map<RouteKey, RouteId>::const_iterator it = d->routes.find(key);
    if (it == d->routes.end()) {
        return RouteToken();
    }
    return RouteToken(it->second, &it->first);
}

} // namespace QES
