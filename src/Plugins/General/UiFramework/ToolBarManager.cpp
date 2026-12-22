#include "ToolBarManager.h"

#include "ActionPool.h"
#include "AppWindow.h"

#include <QAction>
#include <QDebug>
#include <QToolBar>

#include <climits>

namespace QES {
namespace ui {

ToolBarManager::ToolBarManager(AppWindow* shell)
    : UiManager(QStringLiteral("toolbar"))
    , m_window(shell)
    , m_pool(shell)
{
}

ToolBarManager::~ToolBarManager()
{
    // QToolBar 的 parent 是 AppWindow，由 Qt 父子体系统一销毁
}

int ToolBarManager::indexOf(const QString& id) const
{
    for (int i = 0; i < m_bars.size(); ++i) {
        if (m_bars.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

QAction* ToolBarManager::findBefore(const QList<Entry>& entries, int order)
{
    // 排序插入锚点：order 大于新项且 order 最小者；同 order 稳定追加在后
    QAction* before = nullptr;
    int best = INT_MAX;
    for (int i = 0; i < entries.size(); ++i) {
        const Entry& e = entries.at(i);
        if (e.order > order && e.order < best) {
            best   = e.order;
            before = e.action;
        }
    }
    return before;
}

bool ToolBarManager::addToolBar(const QString& id,
                                const QString& title,
                                Qt::ToolBarArea area,
                                int order,
                                const QString& owner)
{
    if (!m_window || id.isEmpty()) {
        qWarning() << "ToolBarManager::addToolBar 工具条 id 为空或 AppWindow 不可用";
        return false;
    }
    if (contains(id)) {
        qWarning() << "ToolBarManager::addToolBar 工具条 id 重复:" << id;
        return false;
    }

    QToolBar* bar = new QToolBar(title, m_window);
    bar->setObjectName(id);

    // 同一区域内按 order 找插入锚点
    QToolBar* before = nullptr;
    int best = INT_MAX;
    for (int i = 0; i < m_bars.size(); ++i) {
        const Bar& b = m_bars.at(i);
        if (b.area == area && b.order > order && b.order < best) {
            best   = b.order;
            before = b.bar;
        }
    }
    if (before) {
        m_window->insertToolBar(before, bar);
    } else {
        m_window->addToolBar(area, bar);
    }

    Bar item;
    item.id    = id;
    item.title = title;
    item.owner = owner;
    item.area  = area;
    item.order = order;
    item.bar   = bar;
    m_bars.append(item);
    return true;
}

bool ToolBarManager::addAction(const QString& toolBarId,
                               const QString& actionId,
                               int order,
                               const QString& owner)
{
    QAction* action = m_pool.action(actionId);
    if (!action) {
        qWarning() << "ToolBarManager::addAction 动作未在本管理器注册:" << actionId;
        return false;
    }
    return addAction(toolBarId, action, order, owner);
}

bool ToolBarManager::addAction(const QString& toolBarId,
                               QAction* action,
                               int order,
                               const QString& owner)
{
    const int index = indexOf(toolBarId);
    if (index < 0) {
        qWarning() << "ToolBarManager::addAction 工具条不存在:" << toolBarId;
        return false;
    }
    if (!action) {
        return false;
    }
    const QString actionId = action->objectName();

    Bar& bar = m_bars[index];
    for (int i = 0; i < bar.entries.size(); ++i) {
        const Entry& e = bar.entries.at(i);
        if (!e.separator && e.actionId == actionId) {
            qWarning() << "ToolBarManager::addAction 动作已在工具条中:" << toolBarId << actionId;
            return false;
        }
    }

    Entry entry;
    entry.actionId = actionId;
    entry.separator = false;
    entry.order    = order;
    entry.owner    = owner;
    entry.action   = action;

    QAction* before = findBefore(bar.entries, order);
    if (before) {
        bar.bar->insertAction(before, action);
    } else {
        bar.bar->addAction(action);
    }
    bar.entries.append(entry);
    return true;
}

bool ToolBarManager::addSeparator(const QString& toolBarId, int order, const QString& owner)
{
    const int index = indexOf(toolBarId);
    if (index < 0) {
        qWarning() << "ToolBarManager::addSeparator 工具条不存在:" << toolBarId;
        return false;
    }

    Bar& bar = m_bars[index];
    Entry entry;
    entry.separator = true;
    entry.order    = order;
    entry.owner    = owner;
    entry.action   = nullptr;

    QAction* before = findBefore(bar.entries, order);
    entry.action = before ? bar.bar->insertSeparator(before)
                          : bar.bar->addSeparator();
    bar.entries.append(entry);
    return true;
}

bool ToolBarManager::removeToolBar(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }

    QToolBar* bar = m_bars.at(index).bar;
    m_window->removeToolBar(bar);
    delete bar; // 分隔符随工具条级联销毁；动作本体 parent 是 AppWindow，不受影响
    m_bars.removeAt(index);
    return true;
}

bool ToolBarManager::removeAction(const QString& toolBarId, const QString& actionId)
{
    const int index = indexOf(toolBarId);
    if (index < 0) {
        return false;
    }

    Bar& bar = m_bars[index];
    for (int i = 0; i < bar.entries.size(); ++i) {
        const Entry& e = bar.entries.at(i);
        if (!e.separator && e.actionId == actionId) {
            bar.bar->removeAction(e.action);
            bar.entries.removeAt(i);
            return true;
        }
    }
    return false;
}

void ToolBarManager::detachFromBars(const QString& actionId)
{
    for (int i = 0; i < m_bars.size(); ++i) {
        Bar& bar = m_bars[i];
        for (int j = bar.entries.size() - 1; j >= 0; --j) {
            const Entry& e = bar.entries.at(j);
            if (!e.separator && e.actionId == actionId) {
                bar.bar->removeAction(e.action);
                bar.entries.removeAt(j);
            }
        }
    }
}

void ToolBarManager::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return;
    }

    // 本池即将销毁的动作 id：摘引用必须先于销毁
    const QStringList ownActionIds = m_pool.idsByOwner(owner);

    for (int i = m_bars.size() - 1; i >= 0; --i) {
        if (m_bars.at(i).owner == owner) {
            removeToolBar(m_bars.at(i).id);
        }
    }

    // 清其他工具条中该 owner 的动作引用与分隔符
    for (int i = 0; i < m_bars.size(); ++i) {
        Bar& bar = m_bars[i];
        for (int j = bar.entries.size() - 1; j >= 0; --j) {
            const Entry e = bar.entries.at(j);
            if (e.owner != owner) {
                continue;
            }
            bar.bar->removeAction(e.action);
            if (e.separator) {
                delete e.action;
            }
            bar.entries.removeAt(j);
        }
    }

    // 先摘除本区域中对"即将销毁动作"的全部引用（引用 owner 可能与动作 owner 不同），
    // 再销毁本管理器自己创建的动作
    for (int i = 0; i < ownActionIds.size(); ++i) {
        detachFromBars(ownActionIds.at(i));
    }
    m_pool.removeByOwner(owner);
}

bool ToolBarManager::createAction(const ActionDesc& desc, const QString& owner)
{
    return m_pool.add(desc, owner);
}

QAction* ToolBarManager::action(const QString& id) const
{
    return m_pool.action(id);
}

bool ToolBarManager::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

QStringList ToolBarManager::toolBarIds() const
{
    QStringList ids;
    for (int i = 0; i < m_bars.size(); ++i) {
        ids.append(m_bars.at(i).id);
    }
    return ids;
}

} // namespace ui
} // namespace QES
