#ifndef CPPEVENTBUS_H
#define CPPEVENTBUS_H
#include "../EventBus.h"
#include "Thread.h"

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <thread>

namespace QES {

/**
 * @brief 纯 C++ 版总线
 *
 * autoDrive = true （默认）：
 *   构造时立刻启动一个驱动线程，线程内循环 exec()，
 *   使用方创建订阅者后什么都不用做，事件自动被消费。
 *
 * autoDrive = false：
 *   不启动驱动线程，由外部周期调用 processEvents()。
 *   Qt 主线程用这种方式，让界面订阅仍然在 GUI 线程执行。
 */
class CppEventBus : public EventBus, public Thread
{
public:
    explicit CppEventBus(bool autoDrive = true);
    ~CppEventBus() override;

    // EventBus interface
public:
    void post(const Task &task) override;
    int  processEvents() override;
    std::thread::id threadId() const override;

    // Thread interface
public:
    void run() override;

public:
    /// 阻塞式事件循环，直到 quit()
    void exec();
    void quit();

private:
    std::deque<Task>        m_tasks;
    std::mutex              m_taskMtx;
    std::condition_variable m_cv;
    bool                    m_quit;

    bool                    m_autoDrive;   ///< 是否自带驱动线程
    mutable std::mutex      m_ownerMtx;    ///< 保护 m_owner
    mutable std::condition_variable m_ownerCv;
    mutable std::thread::id m_owner;       ///< 自动模式下的驱动线程
    mutable bool            m_ownerReady;  ///< 驱动线程是否已就绪
};
}


#endif // CPPEVENTBUS_H
