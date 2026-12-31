#include "Reflection.h"
#include "BusEvent.h"
#include "Log.h"
#include "MethodRegistry.h"

#include <cstdio>

namespace QES {
namespace fwdetail {

//////////////////////////////////////////////////////////////////////////
// class Reflection

Reflection* Reflection::instance()
{
    static Reflection s_instance;
    return &s_instance;
}

void Reflection::add(const TypeInfo& info)
{
    {
        std::lock_guard<std::mutex> lock(m_mtx);

        for (std::size_t i = 0; i < m_items.size(); ++i) {
            if (m_items[i].key != info.key) {
                continue;
            }

            // 同一类型被多个来源登记（REG / ON / PB）时，保留更可读的展示名
            TypeInfo& existing = m_items[i];
            const bool existingIsFallback =
                existing.displayName.empty() || existing.displayName == existing.key;
            const bool incomingIsReadable =
                !info.displayName.empty() && info.displayName != info.key;

            if (existingIsFallback && incomingIsReadable) {
                existing.displayName = info.displayName;
                existing.file        = info.file;
                existing.line        = info.line;
            }
            if (existing.size == 0) {
                existing.size = info.size;
            }
            return;
        }
        m_items.push_back(info);
    }

    QES_LOGD("reflection type %s", info.toString().c_str());
}

bool Reflection::find(const std::string& key, TypeInfo* out) const
{
    std::lock_guard<std::mutex> lock(m_mtx);

    for (std::size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].key == key) {
            if (out) {
                *out = m_items[i];
            }
            return true;
        }
    }
    return false;
}

bool Reflection::findByName(const std::string& displayName, TypeInfo* out) const
{
    std::lock_guard<std::mutex> lock(m_mtx);

    for (std::size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].displayName == displayName) {
            if (out) {
                *out = m_items[i];
            }
            return true;
        }
    }
    return false;
}

bool Reflection::findClass(const std::string& nameOrKey, TypeInfo* out) const
{
    return findByName(nameOrKey, out) || find(nameOrKey, out);
}

std::vector<TypeInfo> Reflection::all() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_items;
}

std::size_t Reflection::size() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_items.size();
}

std::string Reflection::summary() const
{
    const std::vector<TypeInfo> items = all();

    std::string text;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i != 0) {
            text += "\n";
        }
        text += items[i].toString();
    }
    return text;
}

std::vector<std::string> Reflection::eventsOf(const std::string& key) const
{
    std::vector<std::string> result;

    const std::vector<BusEventInfo> events = BusEventRegistry::instance()->ofClass(key);
    for (std::size_t i = 0; i < events.size(); ++i) {
        const BusEventInfo& event = events[i];

        std::string text = (event.direction == BusEventPublish) ? "pub " : "sub ";
        text += event.eventName;
        text += "(";
        text += event.signature;
        text += ")";
        result.push_back(text);
    }
    return result;
}

std::vector<std::string> Reflection::handlersOf(const std::string& key) const
{
    return FuncRegistry::instance()->handlersOf(key);
}

void Reflection::clear()
{
    std::lock_guard<std::mutex> lock(m_mtx);
    m_items.clear();
}

} // namespace fwdetail
} // namespace QES
