#include "ActionManager.h"
#include "Shell.h"

#include <QDebug>

namespace QES {
namespace ui {

ActionDesc::ActionDesc()
    : order(0)
    , handler(nullptr)
    , context(nullptr)
    , checkable(false)
{
}

ActionCategory::ActionCategory()
    : place(PlaceMenu)
    , order(100)
{
}

ActionManager::ActionManager(Shell* shell)
    : m_shell(shell)
{
}

ActionManager::~ActionManager()
{
}

bool ActionManager::addCategory(const QString& id, const QString& title, int place, int order)
{
    if (id.isEmpty()) {
        qWarning() << "ActionManager::addCategory 类别 id 为空";
        return false;
    }

    for (int i = 0; i < m_categories.size(); ++i) {
        if (m_categories.at(i).id == id) {
            qWarning() << "ActionManager::addCategory 类别已存在:" << id;
            return false;
        }
    }

    ActionCategory category;
    category.id    = id;
    category.title = title;
    category.place = place;
    category.order = order;
    m_categories.append(category);
    return true;
}

bool ActionManager::addAction(const QString& categoryId,
                              const ActionDesc& desc,
                              const QString& owner)
{
    if (desc.id.isEmpty()) {
        qWarning() << "ActionManager::addAction 动作 id 为空";
        return false;
    }

    for (int i = 0; i < m_categories.size(); ++i) {
        ActionCategory& category = m_categories[i];
        if (category.id != categoryId) {
            continue;
        }

        for (int j = 0; j < category.actions.size(); ++j) {
            if (category.actions.at(j).first.id == desc.id) {
                qWarning() << "ActionManager::addAction 动作 id 重复:" << desc.id;
                return false;
            }
        }

        category.actions.append(qMakePair(desc, owner));
        if (m_shell) {
            m_shell->rebuild();
        }
        return true;
    }

    qWarning() << "ActionManager::addAction 类别不存在:" << categoryId;
    return false;
}

std::size_t ActionManager::removeActionsByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }

    std::size_t removed = 0;
    for (int i = 0; i < m_categories.size(); ++i) {
        ActionCategory& category = m_categories[i];
        for (int j = category.actions.size() - 1; j >= 0; --j) {
            if (category.actions.at(j).second == owner) {
                category.actions.removeAt(j);
                ++removed;
            }
        }
    }

    if (removed > 0 && m_shell) {
        m_shell->rebuild();
    }
    return removed;
}

const QList<ActionCategory>& ActionManager::categories() const
{
    return m_categories;
}

} // namespace ui
} // namespace QES
