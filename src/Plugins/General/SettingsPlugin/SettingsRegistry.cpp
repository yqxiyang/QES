#include "SettingsPage.h"

#include <QDebug>

#include <algorithm>

namespace QES {
namespace settings {

SettingsPageDesc::SettingsPageDesc()
    : factory(nullptr)
    , order(100)
{
}

SettingsRegistry* SettingsRegistry::instance()
{
    // 进程内唯一：各插件经导出函数拿到的是同一个注册表。
    // 本对象是纯数据容器，不依赖 QObject，静态局部在首次调用时构造。
    static SettingsRegistry s_instance;
    return &s_instance;
}

SettingsRegistry::SettingsRegistry()
{
}

int SettingsRegistry::indexOf(const QString& id) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).page.id == id) {
            return i;
        }
    }
    return -1;
}

bool SettingsRegistry::addPage(const SettingsPageDesc& page, const QString& owner)
{
    if (page.id.trimmed().isEmpty() || !page.factory) {
        qWarning() << "设置页 id 为空或工厂为空，忽略注册:" << page.id;
        return false;
    }
    if (indexOf(page.id) >= 0) {
        qWarning() << "设置页 id 重复，忽略注册:" << page.id;
        return false;
    }

    Entry entry;
    entry.page  = page;
    entry.owner = owner;
    m_entries.append(entry);
    return true;
}

bool SettingsRegistry::updatePage(const SettingsPageDesc& page)
{
    const int index = indexOf(page.id);
    if (index < 0) {
        qWarning() << "设置页不存在，无法修改:" << page.id;
        return false;
    }
    if (!page.factory) {
        qWarning() << "设置页工厂为空，忽略修改:" << page.id;
        return false;
    }

    // owner 不随修改变化，卸载时仍按原归属回收
    m_entries[index].page = page;
    return true;
}

bool SettingsRegistry::removePage(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_entries.removeAt(index);
    return true;
}

void SettingsRegistry::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return;
    }
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).owner == owner) {
            m_entries.removeAt(i);
        }
    }
}

bool SettingsRegistry::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

SettingsPageDesc SettingsRegistry::page(const QString& id) const
{
    const int index = indexOf(id);
    return index < 0 ? SettingsPageDesc() : m_entries.at(index).page;
}

QList<SettingsPageDesc> SettingsRegistry::pages() const
{
    QList<SettingsPageDesc> result;
    result.reserve(m_entries.size());
    for (int i = 0; i < m_entries.size(); ++i) {
        result.append(m_entries.at(i).page);
    }

    std::stable_sort(result.begin(), result.end(),
                     [](const SettingsPageDesc& left, const SettingsPageDesc& right) {
                         if (left.order != right.order) {
                             return left.order < right.order;
                         }
                         return left.title < right.title;
                     });
    return result;
}

} // namespace settings
} // namespace QES
