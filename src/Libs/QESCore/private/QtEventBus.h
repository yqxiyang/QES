#ifndef QTEVENTBUS_H
#define QTEVENTBUS_H

#include "../EventBus.h"

#include <QObject>

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <thread>

class QTimer;

namespace QES {

/**
 * @brief Qt 版总线：供 GUI 主线程使用
 *
 * 主线程的订阅者必须留在 GUI 线程执行，因此不能像普通线程那样给总线
 * 另起驱动线程。这里用 QTimer 在总线所属的 Qt 线程里周期消费队列，
 * post() 额外用 invokeMethod 唤醒一次，缩短延迟。
 *
 * @note 必须在 Qt 线程（通常是主线程，且 QApplication 已构造）里创建。
 */
class QtEventBus : public QObject, public EventBus
{
    Q_OBJECT

public:
    explicit QtEventBus(QObject *parent = nullptr);
    ~QtEventBus() override;

    // EventBus interface
public:
    void post(const Task &task) override;
    int  processEvents() override;
    std::thread::id threadId() const override;

private:
    std::deque<Task>   m_tasks;
    std::mutex         m_taskMtx;
    QTimer            *m_pump;      ///< 在所属 Qt 线程里周期驱动队列
    std::thread::id    m_threadId;  ///< 总线所属的 Qt 线程
};

} // namespace QES

#endif // QTEVENTBUS_H
