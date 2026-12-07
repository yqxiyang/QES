#ifndef EVENT_H
#define EVENT_H
#include "RouteKey.h"
#include "MethodHelper.h"
#include "WorkVisitor.h"
#include "Subscriber.h"
#include "AnyType.h"
namespace QES {

class EventBase
{
public:
    EventBase(){}
    virtual ~EventBase() = default;

    virtual AnyType invoke(HandlerBase * base , Subscriber * object) = 0;
    virtual std::string eventName() = 0;

    /// 路由键：事件名 + 参数类型签名，同名不同参的事件互不干扰
    virtual const RouteKey& key() const = 0;

};




template< typename... Args>
class WorkVisitorEvent :public EventBase{
public:
    using ParamsTuple = std::tuple<typename std::decay<Args>::type...>;
    using WorkVisitorType = WorkVisitor<AnyType,Args...> ;
    WorkVisitorEvent(const std::string& name , ParamsTuple params)
        : m_key(RouteKey::make<ParamsTuple>(name))
        , m_params(std::move(params))
    {

    }


    // EventBase interface
public:
    const RouteKey& key() const final override
    {
        return m_key;
    }

    std::string eventName() final override
    {
        return m_key.name();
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
    RouteKey m_key;       ///< 路由键：事件名 + 参数签名
    ParamsTuple m_params; ///< 缓存待传入的参数

};






}





#endif // EVENT_H
