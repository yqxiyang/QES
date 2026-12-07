#include "DockManager.h"
#include "Shell.h"

#include <QDebug>
#include <QDockWidget>
#include <QWidget>

namespace QES {
namespace ui {

ViewFactory::~ViewFactory()
{
}

DockManager::DockManager(Shell* shell)
    : m_shell(shell)
{
}

DockManager::~DockManager()
{
}

namespace {

Qt::DockWidgetArea toQtArea(DockArea area)
{
    switch (area) {
    case DockLeft:   return Qt::LeftDockWidgetArea;
    case DockRight:  return Qt::RightDockWidgetArea;
    case DockTop:    return Qt::TopDockWidgetArea;
    case DockBottom: return Qt::BottomDockWidgetArea;
    }
    return Qt::RightDockWidgetArea;
}

} // namespace

bool DockManager::addDock(const QString& id,
                          const QString& title,
                          ViewFactory* factory,
                          int order,
                          DockArea area,
                          const QString& owner)
{
    if (!m_shell || !factory) {
        return false;
    }
    if (id.isEmpty() || contains(id)) {
        qWarning() << "DockManager::addDock 面板 id 为空或重复:" << id;
        return false;
    }

    QDockWidget* dock = new QDockWidget(title, m_shell);
    dock->setObjectName(id);
    dock->setWidget(factory->create(dock));
    m_shell->addDockWidget(toQtArea(area), dock);

    Item item;
    item.id    = id;
    item.owner = owner;
    item.order = order;
    item.area  = area;
    item.dock  = dock;
    m_items.append(item);
    return true;
}

std::size_t DockManager::removeDocksByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }

    std::size_t removed = 0;
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items.at(i).owner != owner) {
            continue;
        }

        QDockWidget* dock = static_cast<QDockWidget*>(m_items.at(i).dock);
        if (m_shell && dock) {
            m_shell->removeDockWidget(dock);
            dock->deleteLater();
        }
        m_items.removeAt(i);
        ++removed;
    }
    return removed;
}

bool DockManager::removeDock(const QString& id)
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id != id) {
            continue;
        }

        QDockWidget* dock = static_cast<QDockWidget*>(m_items.at(i).dock);
        if (m_shell && dock) {
            m_shell->removeDockWidget(dock);
            dock->deleteLater();
        }
        m_items.removeAt(i);
        return true;
    }
    return false;
}

bool DockManager::contains(const QString& id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id) {
            return true;
        }
    }
    return false;
}

} // namespace ui
} // namespace QES
