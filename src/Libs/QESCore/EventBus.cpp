#include "EventBus.h"
#include "Log.h"
#include "private/CppEventBus.h"

#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

using namespace QES ;

// ======================================================
// 后端工厂
//   useQt = true ：Qt 后端，靠 QTimer / 事件循环在 GUI 线程消费任务
//   useQt = false：纯 C++ 后端，自带驱动线程，使用方不用管线程
// ======================================================
EventBus* QES::createEventBus(bool useQt)
{
    if (useQt) {
        return createQtEventBus();
    }
    return new CppEventBus(true);
}

EventBus::EventBus()
    : m_threadId(std::this_thread::get_id())
{

}

std::thread::id EventBus::threadId() const
{
    return m_threadId;
}

void EventBus::addSubObject(Subscriber *subScriber)
{
    if (!subScriber) {
        return;
    }

    QES_LOGD("add subscriber %p on thread %llu", subScriber,
             static_cast<unsigned long long>(std::hash<std::thread::id>()(std::this_thread::get_id())));

    std::lock_guard<std::mutex> lock(m_mtx);
    m_subList.push_back(subScriber);
}

void EventBus::removeSubObject(Subscriber *subScriber)
{
    std::lock_guard<std::mutex> lock(m_mtx);
    m_subList.remove(subScriber);
}

bool EventBus::containsSubObject(Subscriber *subScriber) const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::list<Subscriber*>::const_iterator iter = m_subList.begin();
         iter != m_subList.end(); ++iter) {
        if (*iter == subScriber) {
            return true;
        }
    }
    return false;
}

std::vector<Subscriber *> EventBus::subscribers() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return std::vector<Subscriber*>(m_subList.begin(), m_subList.end());
}

std::list< Subscriber *> EventBus::find(const std::string &name)
{
    std::list<Subscriber *> result;

    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::list<Subscriber*>::const_iterator iter = m_subList.begin();
         iter != m_subList.end(); ++iter) {
        if (name == (*iter)->className()) {
            result.push_back(*iter);
        }
    }
    return result;
}
