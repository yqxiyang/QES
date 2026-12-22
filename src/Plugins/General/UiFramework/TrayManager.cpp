#include "TrayManager.h"

#include "ActionPool.h"
#include "AppWindow.h"

#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QMenu>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTimer>
#include <climits>
#include <ActionPool.h>


namespace QES {
namespace ui {

TrayManager::TrayManager(AppWindow* window)
    : UiManager(QStringLiteral("tray"))
    , m_window(window)
    , m_pool(window)
    , m_tray(nullptr)
    , m_menu(new QMenu(window))
    , m_activationHandler(nullptr)
    , m_activationContext(nullptr)
{
    m_menu->setObjectName(QStringLiteral("QESTrayMenu"));

}

TrayManager::~TrayManager()
{
    deactivate();
    // QMenu/QSystemTrayIcon 的 parent 是主窗口，由 Qt 父子体系统一销毁
}

bool TrayManager::isAvailable()
{
    return QSystemTrayIcon::isSystemTrayAvailable();
}

bool TrayManager::activate(const QString& iconPath, const QString& tooltip)
{
    if (!m_window || !isAvailable()) {
        qWarning() << "TrayManager::activate 系统托盘不可用";
        return false;
    }
    if (m_tray) {
        return true; // 幂等
    }

    QIcon icon = iconPath.isEmpty() ? m_window->windowIcon() : QIcon(iconPath);
    if (icon.isNull()) {
        icon = m_window->style()->standardIcon(QStyle::SP_ComputerIcon);
    }

    m_tray = new QSystemTrayIcon(icon, m_window);
    m_tray->setObjectName(QStringLiteral("QESTrayIcon"));
    m_tray->setToolTip(tooltip.isEmpty() ? m_window->windowTitle() : tooltip);
    m_tray->setContextMenu(m_menu);

    // 激活行为：业务接管优先，否则默认双击切换主窗口显隐
    QObject::connect(m_tray, &QSystemTrayIcon::activated, m_tray,
                     [this](QSystemTrayIcon::ActivationReason reason) {
                         if (m_activationHandler) {
                             m_activationHandler(m_activationContext, static_cast<int>(reason));
                             return;
                         }
                         if (reason != QSystemTrayIcon::DoubleClick || !m_window) {
                             return;
                         }
                         if (m_window->isVisible()) {
                             m_window->hide();
                         } else {
                             m_window->showNormal();
                             m_window->activateWindow();
                         }
                     });

    m_tray->show();
    return true;
}

void TrayManager::deactivate()
{
    if (m_tray) {
        m_tray->hide();
        m_tray->deleteLater();
        m_tray = nullptr;
    }
}

bool TrayManager::isActive() const
{
    return m_tray && m_tray->isVisible();
}

void TrayManager::showMessage(const QString& title, const QString& text, int timeoutMs)
{
    if (m_tray) {
        QTimer::singleShot(10,[this,title,text,timeoutMs]{
            m_tray->showMessage(title, text, QSystemTrayIcon::Information, timeoutMs);
        });

    }
}

void TrayManager::setActivationHandler(ActivationHandler handler, void* context)
{
    m_activationHandler = handler;
    m_activationContext = context;
}

bool TrayManager::addAction(const QString& actionId, int order, const QString& owner)
{
    QAction* action = m_pool.action(actionId);
    if (!action) {
        qWarning() << "TrayManager::addAction 动作未在本管理器注册:" << actionId;
        return false;
    }
    return addAction(action, order, owner);
}

bool TrayManager::addAction(QAction* action, int order, const QString& owner)
{
    if (!action) {
        return false;
    }
    const QString actionId = action->objectName();
    for (int i = 0; i < m_entries.size(); ++i) {
        if (!m_entries.at(i).separator && m_entries.at(i).actionId == actionId) {
            qWarning() << "TrayManager::addAction 动作已在托盘菜单中:" << actionId;
            return false;
        }
    }

    Entry entry;
    entry.actionId  = actionId;
    entry.separator = false;
    entry.order     = order;
    entry.owner     = owner;
    entry.action    = action;

    // 排序插入锚点：order 大于新项且 order 最小者；同 order 稳定追加在后
    QAction* before = nullptr;
    int best = INT_MAX;
    for (int i = 0; i < m_entries.size(); ++i) {
        const Entry& e = m_entries.at(i);
        if (e.order > order && e.order < best) {
            best   = e.order;
            before = e.action;
        }
    }
    if (before) {
        m_menu->insertAction(before, action);
    } else {
        m_menu->addAction(action);
    }
    m_entries.append(entry);
    return true;
}

bool TrayManager::addSeparator(int order, const QString& owner)
{
    QAction* before = nullptr;
    int best = INT_MAX;
    for (int i = 0; i < m_entries.size(); ++i) {
        const Entry& e = m_entries.at(i);
        if (e.order > order && e.order < best) {
            best   = e.order;
            before = e.action;
        }
    }

    Entry entry;
    entry.separator = true;
    entry.order     = order;
    entry.owner     = owner;
    entry.action    = before ? m_menu->insertSeparator(before) : m_menu->addSeparator();
    m_entries.append(entry);
    return true;
}

bool TrayManager::removeAction(const QString& actionId)
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (!m_entries.at(i).separator && m_entries.at(i).actionId == actionId) {
            m_menu->removeAction(m_entries.at(i).action);
            m_entries.removeAt(i);
            return true;
        }
    }
    return false;
}

void TrayManager::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return;
    }

    // 本池即将销毁的动作 id：摘引用必须先于销毁
    const QStringList ownActionIds = m_pool.idsByOwner(owner);

    for (int i = m_entries.size() - 1; i >= 0; --i) {
        const Entry e = m_entries.at(i);
        if (e.owner != owner) {
            continue;
        }
        m_menu->removeAction(e.action);
        if (e.separator) {
            delete e.action; // 分隔符是独立 QAction，摘除后需显式销毁
        }
        m_entries.removeAt(i);
    }

    // 先摘除本区域中对"即将销毁动作"的全部引用（引用 owner 可能与动作 owner 不同），
    // 再销毁本管理器自己创建的动作
    for (int i = 0; i < ownActionIds.size(); ++i) {
        detachFromTray(ownActionIds.at(i));
    }
    m_pool.removeByOwner(owner);
}

bool TrayManager::createAction(const ActionDesc& desc, const QString& owner)
{
    return m_pool.add(desc, owner);
}

QAction* TrayManager::action(const QString& id) const
{
    return m_pool.action(id);
}

void TrayManager::shutdown()
{
    deactivate();
}

void TrayManager::detachFromTray(const QString& actionId)
{
    for (int i = m_entries.size() - 1; i >= 0; --i) {
        const Entry& e = m_entries.at(i);
        if (!e.separator && e.actionId == actionId) {
            m_menu->removeAction(e.action);
            m_entries.removeAt(i);
        }
    }
}

} // namespace ui
} // namespace QES
