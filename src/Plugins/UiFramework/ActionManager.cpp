#include "ActionManager.h"

#include "ActionConsumer.h"
#include "AppWindow.h"
#include "MenuManager.h"
#include "ToolBarManager.h"

#include <QAction>
#include <QDebug>
#include <QIcon>
#include <QKeySequence>

namespace QES {
namespace ui {

ActionDesc::ActionDesc()
    : handler(nullptr)
    , context(nullptr)
    , checkable(false)
    , enabled(true)
    , visible(true)
    , checked(false)
{
}

ActionManager::ActionManager(AppWindow* shell)
    : UiManager(QStringLiteral("action"))
    , m_window(shell)
{
}

ActionManager::~ActionManager()
{
    // QAction 的 parent 是 AppWindow，由 Qt 父子体系统一销毁
}

int ActionManager::indexOf(const QString& id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).desc.id == id) {
            return i;
        }
    }
    return -1;
}

bool ActionManager::addAction(const ActionDesc& desc, const QString& owner)
{
    if (!m_window || desc.id.isEmpty()) {
        qWarning() << "ActionManager::addAction 动作 id 为空或 AppWindow 不可用";
        return false;
    }
    if (contains(desc.id)) {
        qWarning() << "ActionManager::addAction 动作 id 重复:" << desc.id;
        return false;
    }

    QAction* action = new QAction(desc.text, m_window);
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
        void (*handler)(void*) = desc.handler;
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

bool ActionManager::removeAction(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }

    // 先摘除各区域引用，再销毁动作本体
    if (m_window) {
        // 遍历全部 manager，通知实现了 ActionConsumer 的区域摘除引用（开放扩展）
        const QStringList ids = m_window->managerIds();
        for (int i = 0; i < ids.size(); ++i) {
            ActionConsumer* consumer = dynamic_cast<ActionConsumer*>(m_window->manager(ids.at(i)));
            if (consumer) {
                consumer->detachAction(id);
            }
        }
    }

    delete m_items.at(index).action;
    m_items.removeAt(index);
    return true;
}

std::size_t ActionManager::removeActionsByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }

    QStringList ids;
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).owner == owner) {
            ids.append(m_items.at(i).desc.id);
        }
    }

    std::size_t removed = 0;
    for (int i = 0; i < ids.size(); ++i) {
        if (removeAction(ids.at(i))) {
            ++removed;
        }
    }
    return removed;
}

bool ActionManager::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

QStringList ActionManager::actionIds() const
{
    QStringList ids;
    for (int i = 0; i < m_items.size(); ++i) {
        ids.append(m_items.at(i).desc.id);
    }
    return ids;
}

ActionDesc ActionManager::actionDesc(const QString& id) const
{
    const int index = indexOf(id);
    if (index < 0) {
        return ActionDesc();
    }

    ActionDesc desc = m_items.at(index).desc;
    const QAction* action = m_items.at(index).action;
    desc.enabled = action->isEnabled();
    desc.visible = action->isVisible();
    desc.checked = action->isChecked();
    return desc;
}

bool ActionManager::trigger(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0 || !m_items.at(index).action->isEnabled()) {
        return false;
    }
    m_items.at(index).action->trigger();
    return true;
}

bool ActionManager::setEnabled(const QString& id, bool enabled)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_items[index].action->setEnabled(enabled);
    return true;
}

bool ActionManager::setVisible(const QString& id, bool visible)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_items[index].action->setVisible(visible);
    return true;
}

bool ActionManager::setChecked(const QString& id, bool checked)
{
    const int index = indexOf(id);
    if (index < 0 || !m_items.at(index).action->isCheckable()) {
        return false;
    }
    m_items[index].action->setChecked(checked);
    return true;
}

bool ActionManager::isEnabled(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).action->isEnabled();
}

bool ActionManager::isVisible(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).action->isVisible();
}

bool ActionManager::isChecked(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).action->isChecked();
}

void ActionManager::removeByOwner(const QString& owner)
{
    removeActionsByOwner(owner);
}

QAction* ActionManager::action(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 ? m_items.at(index).action : nullptr;
}

} // namespace ui
} // namespace QES
