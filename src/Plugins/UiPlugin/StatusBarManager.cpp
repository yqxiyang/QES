#include "StatusBarManager.h"

#include "Shell.h"
#include "ViewFactory.h"

#include <QDebug>
#include <QStatusBar>
#include <QWidget>

namespace QES {
namespace ui {

StatusBarManager::StatusBarManager(Shell* shell)
    : UiManager(QStringLiteral("statusbar"))
    , m_shell(shell)
{
}

StatusBarManager::~StatusBarManager()
{
    // 永久控件的 parent 是状态栏，由 Qt 父子体系统一销毁
}

int StatusBarManager::indexOf(const QString& id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

void StatusBarManager::showMessage(const QString& text, int timeoutMs)
{
    if (m_shell) {
        m_shell->statusBar()->showMessage(text, timeoutMs);
    }
}

void StatusBarManager::clearMessage()
{
    if (m_shell) {
        m_shell->statusBar()->clearMessage();
    }
}

bool StatusBarManager::addPermanentWidget(const QString& id,
                                          ViewFactory* factory,
                                          int order,
                                          const QString& owner)
{
    if (!m_shell || !factory) {
        return false;
    }
    if (id.isEmpty() || contains(id)) {
        qWarning() << "StatusBarManager::addPermanentWidget 控件 id 为空或重复:" << id;
        return false;
    }

    QWidget* widget = factory->create(m_shell->statusBar());
    if (!widget) {
        qWarning() << "StatusBarManager::addPermanentWidget 视图创建失败:" << id << factory->className();
        return false;
    }
    widget->setObjectName(id);

    // 第一个 order 大于新项的位置即插入点；同 order 稳定追加在后
    int pos = m_items.size();
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).order > order) {
            pos = i;
            break;
        }
    }
    m_shell->statusBar()->insertPermanentWidget(pos, widget);

    Item item;
    item.id     = id;
    item.owner  = owner;
    item.order  = order;
    item.widget = widget;
    m_items.insert(pos, item);
    return true;
}

bool StatusBarManager::removeWidget(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }

    QWidget* widget = m_items.at(index).widget;
    if (m_shell && widget) {
        m_shell->statusBar()->removeWidget(widget);
        widget->deleteLater();
    }
    m_items.removeAt(index);
    return true;
}

std::size_t StatusBarManager::removeWidgetsByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }

    std::size_t removed = 0;
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items.at(i).owner == owner) {
            if (removeWidget(m_items.at(i).id)) {
                ++removed;
            }
        }
    }
    return removed;
}

bool StatusBarManager::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

void StatusBarManager::removeByOwner(const QString& owner)
{
    removeWidgetsByOwner(owner);
}

} // namespace ui
} // namespace QES
