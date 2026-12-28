#include "ManagerFactoryRegistry.h"

#include "AppWindow.h"
#include "UiManager.h"

#include <QDebug>

#include <algorithm>

namespace QES {
namespace ui {

ManagerFactoryDesc::ManagerFactoryDesc()
    : order(100)
{
}

ManagerFactoryRegistry* ManagerFactoryRegistry::instance()
{
    static ManagerFactoryRegistry s_instance;
    return &s_instance;
}

ManagerFactoryRegistry::ManagerFactoryRegistry()
{
}

bool ManagerFactoryRegistry::registerFactory(const ManagerFactoryDesc& desc, const QString& owner)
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
    e.desc    = desc;
    e.owner   = owner;
    e.created = false;
    m_entries.append(e);

    // 主窗口已就绪（内置区域已装配，menu 管理器存在）时立即创建并挂载；
    // 未就绪则留给 AppListener::onWindowReady 末尾的 createAll 统一创建
    AppWindow* shell = AppWindow::instance();
    if (shell && shell->manager(QStringLiteral("menu"))) {
        createAll(*shell);
    }
    return true;
}

bool ManagerFactoryRegistry::unregisterFactory(const QString& id)
{
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        if (m_entries.at(i).desc.id == id) {
            m_entries.removeAt(i);
            return true;
        }
    }
    return false;
}

int ManagerFactoryRegistry::removeByOwner(const QString& owner)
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

bool ManagerFactoryRegistry::contains(const QString& id) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).desc.id == id) {
            return true;
        }
    }
    return false;
}

int ManagerFactoryRegistry::createAll(AppWindow& shell)
{
    QList<int> order;
    for (int i = 0; i < m_entries.size(); ++i) {
        if (!m_entries.at(i).created) {
            order.append(i);
        }
    }
    std::stable_sort(order.begin(), order.end(),
                     [this](int a, int b) {
                         return m_entries.at(a).desc.order < m_entries.at(b).desc.order;
                     });

    int createdCount = 0;
    for (int k = 0; k < order.size(); ++k) {
        Entry& e = m_entries[order.at(k)];
        if (e.created) {
            continue;
        }
        // 无论成功与否只尝试一次，避免同一工厂反复失败刷屏
        e.created = true;
        UiManager* mgr = e.desc.factory ? e.desc.factory(shell) : nullptr;
        if (!mgr) {
            qWarning() << "ManagerFactoryRegistry: 工厂未创建出管理器:" << e.desc.id;
            continue;
        }
        if (!shell.addManager(mgr, e.owner)) {
            qWarning() << "ManagerFactoryRegistry: addManager 失败，丢弃:" << e.desc.id;
            delete mgr;
            continue;
        }
        ++createdCount;
    }
    return createdCount;
}

} // namespace ui
} // namespace QES
