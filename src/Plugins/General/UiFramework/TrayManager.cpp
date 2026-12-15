#include "TrayManager.h"

#include "ActionManager.h"
#include "AppWindow.h"

#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QMenu>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTimer>
#include <climits>

namespace {

void onShowWindow(void* context)
{
    Q_UNUSED(context);
    QES::ui::AppWindow* window = QES::ui::AppWindow::instance();
    if (window) {
        window->showNormal();
        window->activateWindow();
    }
}

void onQuit(void* context)
{
    Q_UNUSED(context);
    QApplication::quit();
}

} // namespace

namespace QES {
namespace ui {

TrayManager::TrayManager(AppWindow* window)
    : UiManager(QStringLiteral("tray"))
    , m_window(window)
    , m_tray(nullptr)
    , m_menu(new QMenu(window))
    , m_activationHandler(nullptr)
    , m_activationContext(nullptr)
{
    m_menu->setObjectName(QStringLiteral("QESTrayMenu"));

    // 内置默认菜单：显示主窗口 / 退出。
    // owner 为空 = 框架资源，不随业务插件卸载回收；
    // 仅装配菜单，不 activate()——托盘图标默认不显示，由业务显式开启。
    if (isAvailable()) {
        ActionDesc showWindow;
        showWindow.id      = QStringLiteral("tray.showWindow");
        showWindow.text    = QStringLiteral("显示主窗口");
        showWindow.handler = &onShowWindow;
        m_window->actions()->addAction(showWindow);

        ActionDesc quit;
        quit.id      = QStringLiteral("tray.quit");
        quit.text    = QStringLiteral("退出");
        quit.handler = &onQuit;
        m_window->actions()->addAction(quit);

        addAction(QStringLiteral("tray.showWindow"), 10);
        addSeparator(20);
        addAction(QStringLiteral("tray.quit"), 30);



    }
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
    QAction* action = m_window->actions()->action(actionId);
    if (!action) {
        qWarning() << "TrayManager::addAction 动作未注册:" << actionId;
        return false;
    }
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
}

void TrayManager::shutdown()
{
    deactivate();
}

void TrayManager::detachAction(const QString& actionId)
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
