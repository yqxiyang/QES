#ifndef EVENTBUS_H
#define EVENTBUS_H
#include "Subscriber.h"
#include "Event.h"
#include <cstddef>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace QES {
/**
 * @brief 单线程总线：只管"本线程的订阅者登记"和"把任务送回本线程"
 *
 * 事件的跨线程路由由 EventBusManager 负责，见 dispatchEvent() / requestEvent()。
 *
 * 总线有两种驱动方式：
 *   1. 自动（默认）：创建后自带一个驱动线程，循环消费自己的队列，
 *      使用方完全不用关心线程；
 *   2. 手动：由外部周期调用 processEvents()（Qt 主线程用 QTimer 泵，
 *      保证界面订阅仍在 GUI 线程执行）。
 */
class EventBus
{
public:
    /// 投递到本总线执行线程的任务
    typedef std::function<void()> Task;

    EventBus();
    virtual ~EventBus() = default;

    void addSubObject(Subscriber *subScriber);
    void removeSubObject(Subscriber *subScriber);
    bool containsSubObject(Subscriber *subScriber) const;

    std::list<Subscriber *> find(const std::string & name);
    std::vector<Subscriber *> subscribers() const;

    /**
     * @brief 把任务投递到本总线
     * @note 自动驱动模式下任务由总线自己的驱动线程执行；
     *       手动模式下需要外部调用 processEvents() 才会执行。
     */
    virtual void post(const Task &task) = 0;

    /**
     * @brief 非阻塞处理本总线已投递的任务
     * @return 本次处理的任务数量
     */
    virtual int processEvents() { return 0; }

    /**
     * @brief 本总线的执行线程：投递的任务最终在这个线程里运行
     * @note 订阅者靠它决定就地调用还是跨线程投递；
     *       自动驱动模式下是驱动线程，手动模式下是创建线程。
     */
    virtual std::thread::id threadId() const;

protected:
    std::thread::id        m_threadId; ///< 手动模式下的执行线程（创建线程）
    mutable std::mutex     m_mtx;      ///< 保护 m_subList
    std::list<Subscriber*> m_subList;  ///< 本线程总线上的订阅者
};

/**
 * @brief 创建总线实例
 * @param useQt true 使用 Qt 后端（QTimer/事件循环驱动，供 GUI 主线程）；
 *              false 使用纯 C++ 后端（自带驱动线程，供普通工作线程）
 * @return 新总线指针，调用方负责释放
 */
QESCORE_EXPORT EventBus* createEventBus(bool useQt);

/**
 * @brief 创建 Qt 后端总线（由 private/QtEventBus.cpp 提供实现）
 * @note 必须在该总线所属的 Qt 线程里调用，核心库本身不依赖 Qt。
 */
QESCORE_EXPORT EventBus* createQtEventBus();

}

#endif // EVENTBUS_H
