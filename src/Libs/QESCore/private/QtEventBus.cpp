#include "QtEventBus.h"
#include "../Log.h"

#include <QMetaObject>
#include <QTimer>

using namespace QES;

QtEventBus::QtEventBus(QObject *parent)
    : QObject(parent)
    , m_pump(0)
    , m_threadId(std::this_thread::get_id())
{
    // QTimer 天然属于创建它的线程：主线程的总线就在主线程消费队列，
    // 界面订阅者不会被挪到其它线程执行
    m_pump = new QTimer(this);
    m_pump->setInterval(1);
    connect(m_pump, &QTimer::timeout, this, [this]() { this->processEvents(); });
    m_pump->start();

    QES_LOGD("create QtEventBus");
}

QtEventBus::~QtEventBus()
{
    if (m_pump) {
        m_pump->stop();
    }
}

std::thread::id QtEventBus::threadId() const
{
    return m_threadId;
}

void QtEventBus::post(const Task &task)
{
    if (!task) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        m_tasks.push_back(task);
    }

    // 唤醒所属线程的事件循环，任务主要在 QTimer 泵里执行；
    // 目标线程没有事件分发器时这次唤醒无效，任务会留给下一次泵
    QMetaObject::invokeMethod(this, [this]() { this->processEvents(); },
                              Qt::QueuedConnection);
}

int QtEventBus::processEvents()
{
    std::deque<Task> local;
    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        if (m_tasks.empty()) {
            return 0;
        }
        local.swap(m_tasks);
    }

    for (std::size_t i = 0; i < local.size(); ++i) {
        local[i]();
    }
    return static_cast<int>(local.size());
}

EventBus* QES::createQtEventBus()
{
    return new QtEventBus();
}
