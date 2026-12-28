#include "LogCategoryRegistry.h"

#include <algorithm>

namespace QES {
namespace log {

LogCategoryDesc::LogCategoryDesc()
    : order(100)
{
}

LogCategoryRegistry* LogCategoryRegistry::instance()
{
    static LogCategoryRegistry s_instance;
    return &s_instance;
}

LogCategoryRegistry::LogCategoryRegistry()
{
}

bool LogCategoryRegistry::registerCategory(const LogCategoryDesc& desc, const QString& owner)
{
    if (desc.id.trimmed().isEmpty() || !desc.factory) {
        return false;
    }
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).desc.id == desc.id) {
            return false;
        }
    }
    Entry e;
    e.desc  = desc;
    e.owner = owner;
    m_entries.append(e);
    return true;
}

bool LogCategoryRegistry::unregisterCategory(const QString& id)
{
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).desc.id == id) {
            m_entries.removeAt(i);
            return true;
        }
    }
    return false;
}

int LogCategoryRegistry::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }
    int removed = 0;
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).owner == owner) {
            m_entries.removeAt(i);
            ++removed;
        }
    }
    return removed;
}

QList<LogCategoryDesc> LogCategoryRegistry::categories() const
{
    QList<LogCategoryDesc> result;
    result.reserve(m_entries.size());
    for (int i = 0; i < m_entries.size(); ++i) {
        result.append(m_entries.at(i).desc);
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const LogCategoryDesc& a, const LogCategoryDesc& b) {
                         return a.order < b.order;
                     });
    return result;
}

bool LogCategoryRegistry::contains(const QString& id) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).desc.id == id) {
            return true;
        }
    }
    return false;
}

} // namespace log
} // namespace QES
