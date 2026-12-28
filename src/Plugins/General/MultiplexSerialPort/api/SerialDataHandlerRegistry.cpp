#include "SerialDataHandlerRegistry.h"

namespace QES {
namespace serial {

SerialDataHandlerDesc::SerialDataHandlerDesc()
{
}

SerialDataHandlerRegistry* SerialDataHandlerRegistry::instance()
{
    static SerialDataHandlerRegistry s_instance;
    return &s_instance;
}

SerialDataHandlerRegistry::SerialDataHandlerRegistry()
{
}

bool SerialDataHandlerRegistry::registerHandler(const SerialDataHandlerDesc& desc,
                                                const QString& owner)
{
    if (desc.id.trimmed().isEmpty() || !desc.handler) {
        return false;
    }
    QWriteLocker locker(&m_lock);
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

bool SerialDataHandlerRegistry::unregisterHandler(const QString& id)
{
    QWriteLocker locker(&m_lock);
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).desc.id == id) {
            m_entries.removeAt(i);
            return true;
        }
    }
    return false;
}

int SerialDataHandlerRegistry::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }
    QWriteLocker locker(&m_lock);
    int removed = 0;
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).owner == owner) {
            m_entries.removeAt(i);
            ++removed;
        }
    }
    return removed;
}

QList<SerialDataHandlerDesc> SerialDataHandlerRegistry::handlers() const
{
    QReadLocker locker(&m_lock);
    QList<SerialDataHandlerDesc> result;
    result.reserve(m_entries.size());
    for (int i = 0; i < m_entries.size(); ++i) {
        result.append(m_entries.at(i).desc);
    }
    return result;
}

bool SerialDataHandlerRegistry::contains(const QString& id) const
{
    QReadLocker locker(&m_lock);
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).desc.id == id) {
            return true;
        }
    }
    return false;
}

void SerialDataHandlerRegistry::dispatch(int channelId, const QByteArray& data)
{
    // 锁内只拷贝回调，锁外执行：处理器内部可安全再访问注册表/注销自身
    QList<SerialDataHandler> handlers;
    {
        QReadLocker locker(&m_lock);
        handlers.reserve(m_entries.size());
        for (int i = 0; i < m_entries.size(); ++i) {
            handlers.append(m_entries.at(i).desc.handler);
        }
    }
    for (int i = 0; i < handlers.size(); ++i) {
        if (handlers.at(i)) {
            handlers.at(i)(channelId, data);
        }
    }
}

} // namespace serial
} // namespace QES
