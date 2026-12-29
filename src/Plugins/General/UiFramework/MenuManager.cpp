#include "MenuManager.h"

#include "ActionPool.h"
#include "AppWindow.h"

#include <QAction>
#include <QDebug>
#include <QMenu>
#include <QMenuBar>

#include <climits>

namespace QES {
namespace ui {

MenuManager::MenuManager(AppWindow* shell)
    : UiManager(QStringLiteral("menu"))
    , m_window(shell)
    , m_pool(shell)
    , m_menuBar(shell->menuBar()) // 首次调用即 lazy 创建，此后对象唯一
{
}

MenuManager::~MenuManager()
{
    // QMenu 的 parent 是菜单栏或父菜单，由 Qt 父子体系统一销毁
}

int MenuManager::indexOf(const QString& id) const
{
    for (int i = 0; i < m_menus.size(); ++i) {
        if (m_menus.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

QAction* MenuManager::findBefore(const QList<Entry>& entries, int order)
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

bool MenuManager::addMenu(const QString& id,
                          const QString& title,
                          int order,
                          const QString& parentMenuId,
                          const QString& owner)
{
    if (!m_window || id.isEmpty()) {
        qWarning() << "MenuManager::addMenu 菜单 id 为空或 AppWindow 不可用";
        return false;
    }
    if (contains(id)) {
        qWarning() << "MenuManager::addMenu 菜单 id 重复:" << id;
        return false;
    }

    const int parentIndex = parentMenuId.isEmpty() ? -1 : indexOf(parentMenuId);
    if (!parentMenuId.isEmpty() && parentIndex < 0) {
        qWarning() << "MenuManager::addMenu 父菜单不存在:" << parentMenuId;
        return false;
    }

    QWidget* parent = parentIndex >= 0 ? static_cast<QWidget*>(m_menus.at(parentIndex).menu)
                                       : static_cast<QWidget*>(m_menuBar);
    QMenu* menu = new QMenu(title, parent);
    menu->setObjectName(id);

    // 同级内按 order 找插入锚点
    QAction* before = nullptr;
    int best = INT_MAX;
    if (parentIndex < 0) {
        for (int i = 0; i < m_menus.size(); ++i) {
            const Menu& m = m_menus.at(i);
            if (m.parentId.isEmpty() && m.order > order && m.order < best) {
                best   = m.order;
                before = m.menu->menuAction();
            }
        }
        if (before) {
            m_menuBar->insertMenu(before, menu);
        } else {
            m_menuBar->addMenu(menu);
        }
    } else {
        before = findBefore(m_menus.at(parentIndex).entries, order);
        if (before) {
            m_menus[parentIndex].menu->insertMenu(before, menu);
        } else {
            m_menus[parentIndex].menu->addMenu(menu);
        }

        // 子菜单同时作为父菜单的一个条目登记，参与排序与 owner 清理
        Entry entry;
        entry.refId  = id;
        entry.type   = EntrySubMenu;
        entry.order  = order;
        entry.owner  = owner;
        entry.action = menu->menuAction();
        m_menus[parentIndex].entries.append(entry);
    }

    Menu item;
    item.id       = id;
    item.title    = title;
    item.parentId = parentMenuId;
    item.owner    = owner;
    item.order    = order;
    item.menu     = menu;
    m_menus.append(item);
    return true;
}

void MenuManager::insertActionEntry(Menu& menu, Entry& entry)
{
    QAction* before = findBefore(menu.entries, entry.order);
    if (entry.type == EntrySeparator) {
        entry.action = before ? menu.menu->insertSeparator(before)
                              : menu.menu->addSeparator();
    } else {
        if (before) {
            menu.menu->insertAction(before, entry.action);
        } else {
            menu.menu->addAction(entry.action);
        }
    }
    menu.entries.append(entry);
}

bool MenuManager::addAction(const QString& menuId,
                            const QString& actionId,
                            int order,
                            const QString& owner)
{
    QAction* action = m_pool.action(actionId);
    if (!action) {
        qWarning() << "MenuManager::addAction 动作未在本管理器注册:" << actionId;
        return false;
    }
    return addAction(menuId, action, order, owner);
}

bool MenuManager::addAction(const QString& menuId,
                            QAction* action,
                            int order,
                            const QString& owner)
{
    const int index = indexOf(menuId);
    if (index < 0) {
        qWarning() << "MenuManager::addAction 菜单不存在:" << menuId;
        return false;
    }
    if (!action) {
        return false;
    }
    const QString actionId = action->objectName();

    Menu& menu = m_menus[index];
    for (int i = 0; i < menu.entries.size(); ++i) {
        const Entry& e = menu.entries.at(i);
        if (e.type == EntryAction && e.refId == actionId) {
            qWarning() << "MenuManager::addAction 动作已在菜单中:" << menuId << actionId;
            return false;
        }
    }

    Entry entry;
    entry.refId  = actionId;
    entry.type   = EntryAction;
    entry.order  = order;
    entry.owner  = owner;
    entry.action = action;
    insertActionEntry(menu, entry);
    return true;
}

bool MenuManager::addSeparator(const QString& menuId, int order, const QString& owner)
{
    const int index = indexOf(menuId);
    if (index < 0) {
        qWarning() << "MenuManager::addSeparator 菜单不存在:" << menuId;
        return false;
    }

    Entry entry;
    entry.type   = EntrySeparator;
    entry.order  = order;
    entry.owner  = owner;
    entry.action = nullptr;
    insertActionEntry(m_menus[index], entry);
    return true;
}

void MenuManager::collectWithDescendants(const QString& id, QStringList& ids) const
{
    if (ids.contains(id)) {
        return;
    }
    ids.append(id);
    for (int i = 0; i < m_menus.size(); ++i) {
        if (m_menus.at(i).parentId == id) {
            collectWithDescendants(m_menus.at(i).id, ids);
        }
    }
}

bool MenuManager::removeMenu(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }

    // 自身与全部后代记录都要清除（QMenu 由 Qt 父子树级联销毁）
    QStringList doomed;
    collectWithDescendants(id, doomed);

    const QString parentId = m_menus.at(index).parentId;
    QMenu* menu = m_menus.at(index).menu;

    if (parentId.isEmpty()) {
        m_menuBar->removeAction(menu->menuAction());
    } else {
        const int parentIndex = indexOf(parentId);
        if (parentIndex >= 0) {
            m_menus[parentIndex].menu->removeAction(menu->menuAction());
            QList<Entry>& entries = m_menus[parentIndex].entries;
            for (int i = entries.size() - 1; i >= 0; --i) {
                if (entries.at(i).type == EntrySubMenu && entries.at(i).refId == id) {
                    entries.removeAt(i);
                }
            }
        }
    }

    delete menu;

    for (int i = m_menus.size() - 1; i >= 0; --i) {
        if (doomed.contains(m_menus.at(i).id)) {
            m_menus.removeAt(i);
        }
    }
    return true;
}

bool MenuManager::removeAction(const QString& menuId, const QString& actionId)
{
    const int index = indexOf(menuId);
    if (index < 0) {
        return false;
    }

    Menu& menu = m_menus[index];
    for (int i = 0; i < menu.entries.size(); ++i) {
        const Entry& e = menu.entries.at(i);
        if (e.type == EntryAction && e.refId == actionId) {
            menu.menu->removeAction(e.action);
            menu.entries.removeAt(i);
            return true;
        }
    }
    return false;
}

void MenuManager::detachFromMenus(const QString& actionId)
{
    for (int i = 0; i < m_menus.size(); ++i) {
        Menu& menu = m_menus[i];
        for (int j = menu.entries.size() - 1; j >= 0; --j) {
            const Entry& e = menu.entries.at(j);
            if (e.type == EntryAction && e.refId == actionId) {
                menu.menu->removeAction(e.action);
                menu.entries.removeAt(j);
            }
        }
    }
}

void MenuManager::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return;
    }

    // 本池即将销毁的动作 id：摘引用必须先于销毁
    const QStringList ownActionIds = m_pool.idsByOwner(owner);

    // 先删该 owner 的菜单：只处理"父菜单不在删除集"的顶层节点，其余随父级联
    QStringList owned;
    for (int i = 0; i < m_menus.size(); ++i) {
        if (m_menus.at(i).owner == owner) {
            owned.append(m_menus.at(i).id);
        }
    }
    for (int i = 0; i < owned.size(); ++i) {
        const int index = indexOf(owned.at(i));
        if (index < 0) {
            continue; // 已随父菜单删除
        }
        if (!owned.contains(m_menus.at(index).parentId)) {
            removeMenu(owned.at(i));
        }
    }

    // 再清其他菜单中该 owner 的动作引用与分隔符
    for (int i = 0; i < m_menus.size(); ++i) {
        Menu& menu = m_menus[i];
        for (int j = menu.entries.size() - 1; j >= 0; --j) {
            const Entry e = menu.entries.at(j);
            if (e.owner != owner || e.type == EntrySubMenu) {
                continue;
            }
            menu.menu->removeAction(e.action);
            if (e.type == EntrySeparator) {
                delete e.action; // 分隔符是独立 QAction，摘除后需显式销毁
            }
            menu.entries.removeAt(j);
        }
    }

    // 先摘除本区域中对"即将销毁动作"的全部引用（引用 owner 可能与动作 owner 不同），
    // 再销毁本管理器自己创建的动作
    for (int i = 0; i < ownActionIds.size(); ++i) {
        detachFromMenus(ownActionIds.at(i));
    }
    m_pool.removeByOwner(owner);
}

bool MenuManager::createAction(const ActionDesc& desc, const QString& owner)
{
    return m_pool.add(desc, owner);
}

QAction* MenuManager::action(const QString& id) const
{
    return m_pool.action(id);
}

bool MenuManager::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

QStringList MenuManager::menuIds() const
{
    QStringList ids;
    for (int i = 0; i < m_menus.size(); ++i) {
        ids.append(m_menus.at(i).id);
    }
    return ids;
}

} // namespace ui
} // namespace QES
