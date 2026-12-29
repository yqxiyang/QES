#include "PersonalFieldRegistry.h"

#include <algorithm>

namespace QES {
namespace personal {

PersonalFieldDesc::PersonalFieldDesc()
    : order(100)
{
}

PersonalFieldRegistry* PersonalFieldRegistry::instance()
{
    static PersonalFieldRegistry s_instance;
    return &s_instance;
}

PersonalFieldRegistry::PersonalFieldRegistry()
{
}

bool PersonalFieldRegistry::registerField(const PersonalFieldDesc& desc, const QString& owner)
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

bool PersonalFieldRegistry::unregisterField(const QString& id)
{
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).desc.id == id) {
            m_entries.removeAt(i);
            return true;
        }
    }
    return false;
}

int PersonalFieldRegistry::removeByOwner(const QString& owner)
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

QList<PersonalFieldDesc> PersonalFieldRegistry::fields() const
{
    QList<PersonalFieldDesc> result;
    result.reserve(m_entries.size());
    for (int i = 0; i < m_entries.size(); ++i) {
        result.append(m_entries.at(i).desc);
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const PersonalFieldDesc& a, const PersonalFieldDesc& b) {
                         return a.order < b.order;
                     });
    return result;
}

bool PersonalFieldRegistry::contains(const QString& id) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).desc.id == id) {
            return true;
        }
    }
    return false;
}

} // namespace personal
} // namespace QES
