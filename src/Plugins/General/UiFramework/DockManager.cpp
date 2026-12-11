#include "DockManager.h"
#include "AppWindow.h"

#include <QDebug>
#include <QDockWidget>
#include <QWidget>

namespace QES {
namespace ui {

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

DockManager::DockManager(AppWindow* shell)
    : UiManager(QStringLiteral("dock"))
    , m_window(shell)
{
}

DockManager::~DockManager()
{
    // QDockWidget 的 parent 是 AppWindow，由 Qt 父子体系统一销毁
}

int DockManager::indexOf(const QString& id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

bool DockManager::addDock(const QString& id,
                          const QString& title,
                          ViewFactory* factory,
                          int order,
                          DockArea area,
                          const QString& owner)
{
    if (!m_window || !factory) {
        return false;
    }
    if (id.isEmpty() || contains(id)) {
        qWarning() << "DockManager::addDock 面板 id 为空或重复:" << id;
        return false;
    }

    QDockWidget* dock = new QDockWidget(title, m_window);
    dock->setObjectName(id);

    QWidget* view = factory->create(dock);
    if (!view) {
        qWarning() << "DockManager::addDock 视图创建失败:" << id << factory->className();
        delete dock;
        return false;
    }
    dock->setWidget(view);
    m_window->addDockWidget(toQtArea(area), dock);

    Item item;
    item.id    = id;
    item.owner = owner;
    item.order = order;
    item.area  = area;
    item.dock  = dock;
    m_items.append(item);
    return true;
}

bool DockManager::removeDock(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }

    QDockWidget* dock = m_items.at(index).dock;
    if (m_window && dock) {
        m_window->removeDockWidget(dock);
        dock->deleteLater();
    }
    m_items.removeAt(index);
    return true;
}

std::size_t DockManager::removeDocksByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }

    std::size_t removed = 0;
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items.at(i).owner == owner) {
            if (removeDock(m_items.at(i).id)) {
                ++removed;
            }
        }
    }
    return removed;
}

bool DockManager::showDock(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_items[index].dock->show();
    return true;
}

bool DockManager::hideDock(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_items[index].dock->hide();
    return true;
}

bool DockManager::toggleDock(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    QDockWidget* dock = m_items[index].dock;
    dock->setVisible(!dock->isVisible());
    return true;
}

bool DockManager::setDockArea(const QString& id, DockArea area)
{
    const int index = indexOf(id);
    if (index < 0 || !m_window) {
        return false;
    }

    QDockWidget* dock = m_items[index].dock;
    const bool visible = dock->isVisible();
    m_window->removeDockWidget(dock);
    m_window->addDockWidget(toQtArea(area), dock);
    dock->setVisible(visible);

    m_items[index].area = area;
    return true;
}

bool DockManager::isVisible(const QString& id) const
{
    const int index = indexOf(id);
    return index >= 0 && m_items.at(index).dock->isVisible();
}

bool DockManager::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

void DockManager::removeByOwner(const QString& owner)
{
    removeDocksByOwner(owner);
}

} // namespace ui
} // namespace QES
