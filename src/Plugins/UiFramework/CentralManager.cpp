#include "CentralManager.h"

#include "CentralListener.h"
#include "AppWindow.h"
#include "ViewFactory.h"

#include <QDebug>
#include <QTabWidget>
#include <QWidget>

namespace QES {
namespace ui {

CentralManager::CentralManager(AppWindow* shell)
    : UiManager(QStringLiteral("central"))
    , m_window(shell)
    , m_tabs(new QTabWidget(shell))
{
    m_tabs->setObjectName(QStringLiteral("QESCentralTabs"));
    m_tabs->setTabsClosable(true);
    m_tabs->setDocumentMode(true);
    m_window->setCentralWidget(m_tabs);

    QObject::connect(m_tabs, &QTabWidget::tabCloseRequested, m_tabs,
                     [this](int index) {
                         closePage(pageIdOf(m_tabs->widget(index)));
                     });
    QObject::connect(m_tabs, &QTabWidget::currentChanged, m_tabs,
                     [this](int) {
                         notifyCurrentChanged();
                     });
}

CentralManager::~CentralManager()
{
    // 本类先于 QTabWidget 销毁，断开信号避免 lambda 悬挂
    QObject::disconnect(m_tabs, &QTabWidget::tabCloseRequested, nullptr, nullptr);
    QObject::disconnect(m_tabs, &QTabWidget::currentChanged, nullptr, nullptr);
}

int CentralManager::indexOf(const QString& id) const
{
    for (int i = 0; i < m_pages.size(); ++i) {
        if (m_pages.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

QString CentralManager::pageIdOf(QWidget* view) const
{
    for (int i = 0; i < m_pages.size(); ++i) {
        if (m_pages.at(i).view == view) {
            return m_pages.at(i).id;
        }
    }
    return QString();
}

bool CentralManager::openPage(const QString& id,
                              const QString& title,
                              ViewFactory* factory,
                              const QString& owner)
{
    if (id.isEmpty() || !factory) {
        return false;
    }
    if (contains(id)) {
        return activatePage(id);
    }

    QWidget* view = factory->create(m_tabs);
    if (!view) {
        qWarning() << "CentralManager::openPage 视图创建失败:" << id << factory->className();
        return false;
    }

    view->setObjectName(id);
    m_tabs->addTab(view, title);

    Page page;
    page.id    = id;
    page.owner = owner;
    page.view  = view;
    m_pages.append(page);

    m_tabs->setCurrentWidget(view);
    return true;
}

bool CentralManager::closePage(const QString& id)
{
    if (!contains(id) || m_closing.contains(id)) {
        return false;
    }

    m_closing.insert(id);
    const QList<CentralListener*> snapshot = m_listeners;
    for (int i = 0; i < snapshot.size(); ++i) {
        CentralListener* listener = snapshot.at(i);
        if (listener && !listener->onPageClosing(id)) {
            m_closing.remove(id);
            return false;
        }
    }
    m_closing.remove(id);

    return removePage(id);
}

bool CentralManager::removePage(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }

    QWidget* view = m_pages.at(index).view;
    const int tabIndex = m_tabs->indexOf(view);
    if (tabIndex >= 0) {
        m_tabs->removeTab(tabIndex); // removeTab 不销毁视图
    }
    m_pages.removeAt(index);
    view->deleteLater();
    return true;
}

std::size_t CentralManager::removePagesByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return 0;
    }

    QStringList ids;
    for (int i = 0; i < m_pages.size(); ++i) {
        if (m_pages.at(i).owner == owner) {
            ids.append(m_pages.at(i).id);
        }
    }

    std::size_t removed = 0;
    for (int i = 0; i < ids.size(); ++i) {
        if (removePage(ids.at(i))) {
            ++removed;
        }
    }
    return removed;
}

bool CentralManager::activatePage(const QString& id)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    m_tabs->setCurrentWidget(m_pages.at(index).view);
    return true;
}

QString CentralManager::currentPageId() const
{
    return pageIdOf(m_tabs->currentWidget());
}

QStringList CentralManager::pageIds() const
{
    QStringList ids;
    for (int i = 0; i < m_pages.size(); ++i) {
        ids.append(m_pages.at(i).id);
    }
    return ids;
}

bool CentralManager::contains(const QString& id) const
{
    return indexOf(id) >= 0;
}

bool CentralManager::addListener(CentralListener* listener)
{
    if (!listener || m_listeners.contains(listener)) {
        return false;
    }
    m_listeners.append(listener);
    return true;
}

bool CentralManager::removeListener(CentralListener* listener)
{
    const int index = m_listeners.indexOf(listener);
    if (index < 0) {
        return false;
    }
    m_listeners.removeAt(index);
    return true;
}

void CentralManager::removeByOwner(const QString& owner)
{
    removePagesByOwner(owner);
}

void CentralManager::notifyCurrentChanged()
{
    const QString id = currentPageId();
    const QList<CentralListener*> snapshot = m_listeners;
    for (int i = 0; i < snapshot.size(); ++i) {
        if (snapshot.at(i)) {
            snapshot.at(i)->onCurrentPageChanged(id);
        }
    }
}

} // namespace ui
} // namespace QES
