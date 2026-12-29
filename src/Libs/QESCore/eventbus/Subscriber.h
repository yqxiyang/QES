#ifndef SUBSCRIBER_H
#define SUBSCRIBER_H
#include <QESCore_global.h>
#include <functional>
#include <memory>
#include <string>
#include <thread>

namespace QES{

class EventBus;
class Subscriber;

namespace detail {
class SubscriberDispatchState;
}

/// 订阅者过滤器：返回 true 表示该订阅者接收本次事件
typedef std::function<bool(Subscriber*)> SubscriberFilter;

/**
 * @brief 订阅者基类
 *
 * 构造时拿到"本线程"的总线并登记；该总线首次被访问时由管理器自动创建，
 * 并默认自带驱动线程，因此使用方不需要关心线程与事件循环。
 *
 * 事件的执行线程由所属总线的执行线程决定：
 *   - 普通线程：总线自带驱动线程，handler 在驱动线程执行；
 *   - Qt 主线程：总线由 QTimer 泵驱动，handler 仍在 GUI 线程执行。
 *
 * @note 本类不包含任何 Qt 类型。
 */
class  QESCORE_EXPORT Subscriber
{
public:
    Subscriber();
    virtual ~Subscriber();

    /**
     * @brief 停止接收新事件，并等待已进入的 handler 执行完毕
     * @note 非平凡派生类的所有者必须在派生类析构开始前调用本函数；
     *       基类析构中的兜底调用无法保护已经析构的派生类字段。
     * @warning 禁止在当前对象正在执行的 handler 内销毁或 shutdown 该对象。
     */
    void shutdown();

    /**
     * @brief 是否仍在接收事件
     * @return false 表示已经 shutdown（或正在关闭中）
     * @note 只读查询，不改变派发语义；不要放进每个事件的热路径分支，
     *       它只用于收尾判断、调试与日志。
     */
    bool isAccepting() const;

    /// 内部派发入口：共享的是生命周期控制块，不是 Subscriber 所有权。
    const std::shared_ptr<detail::SubscriberDispatchState>& dispatchState() const;

    std::string className();

    /**
     * @brief 订阅者的事件执行线程
     * @return 所属总线的执行线程；没有总线时退回构造线程
     */
    virtual std::thread::id affinity() const;

    /**
     * @brief 订阅者所属的总线
     * @return 总线指针，跨线程投递用它把任务送回执行线程
     */
    EventBus* bus() const;

protected:
    /// 由框架基类指定总线（ServiceModule/GuiModule 用），默认构造仍绑当前线程
    explicit Subscriber(EventBus* bus);

    /// 从总线摘除订阅并置空 m_bus；供需要在 release 前脱离总线的派生类调用
    void detachFromBus();

private:
    EventBus* m_bus; ///< 构造时登记的总线，决定 handler 的执行线程
    std::shared_ptr<detail::SubscriberDispatchState> m_dispatchState;
};
}

#endif // SUBSCRIBER_H
