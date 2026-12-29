#include "EventStatistic.h"

#include <cstdio>

namespace QES {

std::atomic<bool> EventStatistic::s_enabled(true);

//////////////////////////////////////////////////////////////////////////
// struct EventStat

EventStat::EventStat()
    : posted(0)
    , dispatched(0)
    , failed(0)
    , dropped(0)
    , maxMicros(0.0)
{
}

//////////////////////////////////////////////////////////////////////////
// class EventStatistic

EventStatistic* EventStatistic::instance()
{
    static EventStatistic s_instance;
    return &s_instance;
}

EventStat& EventStatistic::slot(const std::string& eventName)
{
    // 调用方已持锁
    std::map<std::string, EventStat>::iterator iter = m_stats.find(eventName);
    if (iter == m_stats.end()) {
        iter = m_stats.insert(std::make_pair(eventName, EventStat())).first;
    }
    return iter->second;
}

void EventStatistic::recordPosted(const std::string& eventName)
{
    if (!s_enabled.load(std::memory_order_relaxed)) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mtx);
    ++slot(eventName).posted;
}

void EventStatistic::recordDispatched(const std::string& eventName, double micros)
{
    if (!s_enabled.load(std::memory_order_relaxed)) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mtx);
    EventStat& stat = slot(eventName);
    ++stat.dispatched;
    if (micros > stat.maxMicros) {
        stat.maxMicros = micros;
    }
}

void EventStatistic::recordFailed(const std::string& eventName)
{
    if (!s_enabled.load(std::memory_order_relaxed)) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mtx);
    ++slot(eventName).failed;
}

void EventStatistic::recordDropped(const std::string& eventName)
{
    if (!s_enabled.load(std::memory_order_relaxed)) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_mtx);
    ++slot(eventName).dropped;
}

EventStat EventStatistic::get(const std::string& eventName) const
{
    std::lock_guard<std::mutex> lock(m_mtx);

    std::map<std::string, EventStat>::const_iterator iter = m_stats.find(eventName);
    if (iter == m_stats.end()) {
        return EventStat();
    }
    return iter->second;
}

std::vector<std::pair<std::string, EventStat> > EventStatistic::all() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return std::vector<std::pair<std::string, EventStat> >(m_stats.begin(), m_stats.end());
}

std::string EventStatistic::summary() const
{
    const std::vector<std::pair<std::string, EventStat> > items = all();

    std::string text;
    char line[256];

    for (std::size_t i = 0; i < items.size(); ++i) {
        std::snprintf(line, sizeof(line),
                      "%-24s posted=%-6d dispatched=%-6d failed=%-4d dropped=%-4d max=%.1fus",
                      items[i].first.c_str(),
                      static_cast<int>(items[i].second.posted),
                      static_cast<int>(items[i].second.dispatched),
                      static_cast<int>(items[i].second.failed),
                      static_cast<int>(items[i].second.dropped),
                      items[i].second.maxMicros);
        if (i != 0) {
            text += "\n";
        }
        text += line;
    }
    return text;
}

void EventStatistic::reset()
{
    std::lock_guard<std::mutex> lock(m_mtx);
    m_stats.clear();
}

} // namespace QES
