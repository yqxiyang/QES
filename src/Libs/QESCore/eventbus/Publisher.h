#ifndef PUBLISHER_H
#define PUBLISHER_H
#include "QESCore_global.h"
#include "Event.h"
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <utility>

namespace QES {



class QESCORE_EXPORT Publisher
{
public:
    Publisher();

    /// 广播发布，丢弃返回值
    template< typename ... Args>
    void postEvent(const std::string& pubName, Args&&... args){
        publishEvent(pubName, std::forward<Args>(args)...);
    }

    template< typename ... Args>
    void postEvent(const RouteToken& route, Args&&... args){
        postEvent(makeEvent(route, std::forward<Args>(args)...));
    }

    /**
     * @brief 发布并取返回值（同步语义）
     *
     * 跨线程的处理器不会被丢下：本线程会阻塞等它们执行完再返回。
     * 同线程的订阅者仍是就地调用，不会等待自己。
     *
     * @return 第一个非空返回值（同线程结果优先）
     * @warning 目标线程必须正在驱动自己的队列（exec / processEvents），
     *          否则这里会一直等下去；需要超时请改用 requestEvent()。
     */
    template<typename ... Args>
    AnyType invokeEvent(const std::string& pubName, Args&&... args){
       return requestEventImpl(makeEvent(pubName, std::forward<Args>(args)...),
                               std::chrono::milliseconds(0), SubscriberFilter());
    }

    template<typename ... Args>
    AnyType invokeEvent(const RouteToken& route, Args&&... args){
       return requestEventImpl(makeEvent(route, std::forward<Args>(args)...),
                               std::chrono::milliseconds(0), SubscriberFilter());
    }

    /**
     * @brief 直接调用：忽略目标归属线程，在当前线程同步执行完 handler
     * @warning 绕过归属线程，调用方自行保证线程安全（非 GUI 线程调 GUI 对象用）
     */
    template<typename ... Args>
    AnyType invokeDirect(const std::string& pubName, Args&&... args){
        return invokeDirectImpl(makeEvent(pubName, std::forward<Args>(args)...));
    }

    template<typename ... Args>
    AnyType invokeDirect(const RouteToken& route, Args&&... args){
        return invokeDirectImpl(makeEvent(route, std::forward<Args>(args)...));
    }

    /**
     * @brief 定向发布：只投递给能 dynamic_cast 到 Target 的订阅者
     * @tparam Target 接收者类型，派生类实例同样命中
     * @code
     *   postTo<MyWidget>("dataChanged", 1, 2);
     * @endcode
     */
    template<typename Target, typename ... Args>
    void postTo(const std::string& pubName, Args&&... args){
        publishEventTo(typedFilter<Target>(), pubName, std::forward<Args>(args)...);
    }

    /**
     * @brief 定向发布：只投递给指定订阅者实例
     * @code
     *   postTo(widget, "dataChanged", 1, 2);
     * @endcode
     */
    template<typename ... Args>
    void postTo(Subscriber* target, const std::string& pubName, Args&&... args){
        publishEventTo(instanceFilter(target), pubName, std::forward<Args>(args)...);
    }

    /**
     * @brief 同步请求：派发并等待全部处理器（含跨线程）执行完毕
     * @param timeout 跨线程等待超时，<=0 表示无限等待
     * @return 第一个非空返回值（同线程结果优先）
     * @note 同线程订阅者就地调用，不会等待自己；跨线程处理器要求目标线程
     *       正在驱动自己的队列，否则只能等到超时。
     */
    template<typename ... Args>
    AnyType requestEvent(const std::string& pubName,
                         std::chrono::milliseconds timeout,
                         Args&&... args){
        return requestEventImpl(makeEvent(pubName, std::forward<Args>(args)...),
                                timeout, SubscriberFilter());
    }

private:
    /// 类型定向过滤器：dynamic_cast 命中的订阅者（含派生类）才接收
    template<typename Target>
    static SubscriberFilter typedFilter()
    {
        return [](Subscriber* sub) { return dynamic_cast<Target*>(sub) != nullptr; };
    }

    /// 实例定向过滤器：只有同一个对象才接收
    static SubscriberFilter instanceFilter(Subscriber* target)
    {
        return [target](Subscriber* sub) { return sub == target; };
    }


    template< typename ... Args>
    AnyType
    publishEvent(const std::string& pubName, Args&&... args)
    {
        return postEvent(makeEvent(pubName, std::forward<Args>(args)...));
    }

    template< typename ... Args>
    AnyType
    publishEventTo(const SubscriberFilter& filter,
                   const std::string& pubName, Args&&... args)
    {
        return postEvent(makeEvent(pubName, std::forward<Args>(args)...), filter);
    }

    AnyType postEvent(std::shared_ptr<EventBase> base);
    AnyType postEvent(std::shared_ptr<EventBase> base, const SubscriberFilter& filter);
    AnyType requestEventImpl(std::shared_ptr<EventBase> base,
                             std::chrono::milliseconds timeout,
                             const SubscriberFilter& filter);
    AnyType invokeDirectImpl(std::shared_ptr<EventBase> base);
};




}
#endif // PUBLISHER_H
