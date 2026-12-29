#include "BusEvent.h"
#include "Log.h"

#include <cstdio>

namespace QES {

//////////////////////////////////////////////////////////////////////////
// class BusEventInfo

BusEventInfo::BusEventInfo()
    : direction(BusEventSubscribe)
    , line(0)
{
}

BusEventInfo::BusEventInfo(const std::string& cls,
                           const std::string& event,
                           const std::string& sig,
                           BusEventDirection dir,
                           const char* filePath,
                           int lineNumber)
    : className(cls)
    , eventName(event)
    , signature(sig)
    , direction(dir)
    , file(filePath ? filePath : "")
    , line(lineNumber)
{
}

bool BusEventInfo::operator==(const BusEventInfo& rhs) const
{
    return className == rhs.className
        && eventName == rhs.eventName
        && signature == rhs.signature
        && direction == rhs.direction;
}

std::string BusEventInfo::toString() const
{
    std::string text;
    text += (direction == BusEventSubscribe) ? "[sub] " : "[pub] ";
    text += className;
    text += " event=";
    text += eventName;
    text += " sig=";
    text += signature;
    text += " @";
    text += file;
    text += ":";

    char number[16];
    std::snprintf(number, sizeof(number), "%d", line);
    text += number;

    return text;
}

//////////////////////////////////////////////////////////////////////////
// class BusEventRegistry

BusEventRegistry* BusEventRegistry::instance()
{
    static BusEventRegistry s_instance;
    return &s_instance;
}

void BusEventRegistry::add(const BusEventInfo& info)
{
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        for (std::size_t i = 0; i < m_items.size(); ++i) {
            if (m_items[i] == info) {
                return; // 完全重复的登记忽略（同一个类在多个 DLL 里各有一份定义时常见）
            }
        }
        m_items.push_back(info);
    }

    QES_LOGD("bus event %s", info.toString().c_str());
}

std::vector<BusEventInfo> BusEventRegistry::all() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_items;
}

std::vector<BusEventInfo> BusEventRegistry::ofClass(const std::string& className) const
{
    std::vector<BusEventInfo> result;

    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].className == className) {
            result.push_back(m_items[i]);
        }
    }
    return result;
}

std::vector<BusEventInfo> BusEventRegistry::subscribersOf(const std::string& eventName) const
{
    std::vector<BusEventInfo> result;

    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].direction == BusEventSubscribe && m_items[i].eventName == eventName) {
            result.push_back(m_items[i]);
        }
    }
    return result;
}

std::vector<std::string> BusEventRegistry::checkSignatures() const
{
    std::vector<BusEventInfo> items;
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        items = m_items;
    }

    std::vector<std::string> problems;

    for (std::size_t i = 0; i < items.size(); ++i) {
        const std::string& name = items[i].eventName;

        // 同名事件只在第一次遇到时整体处理，避免重复报告
        bool handled = false;
        for (std::size_t k = 0; k < i; ++k) {
            if (items[k].eventName == name) {
                handled = true;
                break;
            }
        }
        if (handled) {
            continue;
        }

        // 收集该事件名下去重后的发布 / 订阅签名
        std::vector<std::string> pubSignatures;
        std::vector<std::string> subSignatures;
        for (std::size_t j = 0; j < items.size(); ++j) {
            if (items[j].eventName != name) {
                continue;
            }
            std::vector<std::string>& bucket =
                (items[j].direction == BusEventPublish) ? pubSignatures : subSignatures;

            bool duplicated = false;
            for (std::size_t m = 0; m < bucket.size(); ++m) {
                if (bucket[m] == items[j].signature) {
                    duplicated = true;
                    break;
                }
            }
            if (!duplicated) {
                bucket.push_back(items[j].signature);
            }
        }

        // 只有单侧登记不算冲突
        if (pubSignatures.empty() || subSignatures.empty()) {
            continue;
        }

        // 两侧签名集合必须完全一致
        bool same = (pubSignatures.size() == subSignatures.size());
        for (std::size_t a = 0; a < pubSignatures.size() && same; ++a) {
            bool found = false;
            for (std::size_t b = 0; b < subSignatures.size(); ++b) {
                if (pubSignatures[a] == subSignatures[b]) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                same = false;
            }
        }

        if (same) {
            continue;
        }

        std::string text = "signature mismatch on event '";
        text += name;
        text += "': pub=";
        for (std::size_t a = 0; a < pubSignatures.size(); ++a) {
            if (a != 0) {
                text += "|";
            }
            text += pubSignatures[a];
        }
        text += " sub=";
        for (std::size_t b = 0; b < subSignatures.size(); ++b) {
            if (b != 0) {
                text += "|";
            }
            text += subSignatures[b];
        }
        problems.push_back(text);
    }

    return problems;
}

void BusEventRegistry::logSummary() const
{
    const std::vector<BusEventInfo> items = all();

    QES_LOGD("bus event sheet: %d entries", static_cast<int>(items.size()));
    for (std::size_t i = 0; i < items.size(); ++i) {
        QES_LOGD("  %s", items[i].toString().c_str());
    }

    const std::vector<std::string> problems = checkSignatures();
    for (std::size_t i = 0; i < problems.size(); ++i) {
        QES_LOGW("  %s", problems[i].c_str());
    }
}

std::vector<std::string> BusEventRegistry::eventNames() const{
    std::vector<std::string> result;

    std::lock_guard<std::mutex> lock(m_mtx);
    for (std::size_t i = 0; i < m_items.size(); ++i) {
        bool exists = false;
        for (std::size_t j = 0; j < result.size(); ++j) {
            if (result[j] == m_items[i].eventName) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            result.push_back(m_items[i].eventName);
        }
    }
    return result;
}

std::size_t BusEventRegistry::size() const
{
    std::lock_guard<std::mutex> lock(m_mtx);
    return m_items.size();
}

void BusEventRegistry::clear()
{
    std::lock_guard<std::mutex> lock(m_mtx);
    m_items.clear();
}

} // namespace QES
