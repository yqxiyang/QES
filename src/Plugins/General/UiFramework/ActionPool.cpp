#include "ActionPool.h"

#include <QAction>
#include <QDebug>
#include <QIcon>
#include <QKeySequence>

namespace QES {
namespace ui {

ActionDesc::ActionDesc()
    : context(nullptr)
    , checkable(false)
    , enabled(true)
    , visible(true)
    , checked(false)
{
}

ActionPool::ActionPool(QObject* parent)
    : m_parent(parent)
{
}

ActionPool::~ActionPool()
{
    for (int i = 0; i < m_items.size(); ++i) {
        delete m_items.at(i).action;
    }
    m_items.clear();
}

int ActionPool::indexOf(const QString& id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).desc.id == id) {
            return i;
        }
    }
    return -1;
}

bool ActionPool::add(const ActionDesc& desc, const QString& owner)
{
    if (!m_parent || desc.id.isEmpty()) {
        qWarning() << "ActionPool::add 动作 id 为空或 parent 不可用";
        return false;
    }
    if (contains(desc.id)) {
        qWarning() << "ActionPool::add 动作 id 重复:" << desc.id;
        return false;
    }

    QAction* action = new QAction(desc.text, m_parent);
    action->setObjectName(desc.id);
    if (!desc.iconPath.isEmpty()) {
        action->setIcon(QIcon(desc.iconPath));
    }
    if (!desc.shortcut.isEmpty()) {
        action->setShortcut(QKeySequence(desc.shortcut));
    }
    action->setCheckable(desc.checkable);
    action->setEnabled(desc.enabled);
    action->setVisible(desc.visible);
    if (desc.checkable) {
        action->setChecked(desc.checked);
    }

    if (desc.handler) {
        ActionHandler handler = desc.handler;
        void* context = desc.context;
        QObject::connect(action, &QAction::triggered, action, [handler, context]() {
            handler(context);
        });
    }

    Item item;
    item.desc   = desc;
    item.owner  = owner;
    item.action = action;
    m_items.append(item);
    return true;
}

bool ActionPool::remove(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    delete m_items.at(index).action;
    m_items.removeAt(index);
    return true;
}

QStringList ActionPool::idsByOwner(const QString& owner) const
{
    QStringList ids;
    if (owner.isEmpty()) {
        return ids;
    }
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).owner == owner) {
            ids.append(m_items.at(i).desc.id);
        }
    }
    return ids;
}

std::size_t ActionPool::removeByOwner(const QString& owner)
{
    const QStringList ids = idsByOwner(owner);
    std::size_t removed = 0;
    for (int i = 0; i < ids.size(); ++i) {
        if (remove(ids.at(i))) {
            ++removed;
        }
    }
    return removed;
}

bool ActionPool::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

QStringList ActionPool::ids() const
{
    QStringList ids;
    for (int i = 0; i < m_items.size(); ++i) {
        ids.append(m_items.at(i).desc.id);
    }
    return ids;
}

ActionDesc ActionPool::desc(const QString& id) const
{
    const int index = indexOf(id);
    if (index < 0) {
        return ActionDesc();
    }
    ActionDesc d = m_items.at(index).desc;
    const QAction* action = m_items.at(index).action;
    d.enabled = action->isEnabled();
    d.visible = action->isVisible();
    d.checked = action->isChecked();
    return d;
}

bool ActionPool::trigger(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0 || !m_items.at(index).action->isEnabled()) {
        return false;
    }
    m_items.at(index).action->trigger();
    return true;
}

bool ActionPool::setEnabled(const QString& id, bool enabled)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_items[index].action->setEnabled(enabled);
    return true;
}

bool ActionPool::setVisible(const QString& id, bool visible)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_items[index].action->setVisible(visible);
    return true;
}

bool ActionPool::setChecked(const QString& id, bool checked)
{
    const int index = indexOf(id);
    if (index < 0 || !m_items.at(index).action->isCheckable()) {
        return false;
    }
    m_items[index].action->setChecked(checked);
    return true;
}

bool ActionPool::isEnabled(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).action->isEnabled();
}

bool ActionPool::isVisible(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).action->isVisible();
}

bool ActionPool::isChecked(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).action->isChecked();
}

QAction* ActionPool::action(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 ? m_items.at(index).action : nullptr;
}

} // namespace ui
} // namespace QES
