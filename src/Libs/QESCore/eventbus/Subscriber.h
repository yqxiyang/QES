#ifndef SUBSCRIBER_H
#define SUBSCRIBER_H
#include <QESCore_global.h>
#include <functional>
#include <string>
#include <thread>

namespace QES{

class EventBus;
class Subscriber;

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

private:
    EventBus* m_bus; ///< 构造时登记的总线，决定 handler 的执行线程
};
}

#endif // SUBSCRIBER_H
