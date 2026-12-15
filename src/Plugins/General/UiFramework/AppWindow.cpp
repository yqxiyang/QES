#include "AppWindow.h"

#include "ActionManager.h"
#include "CentralManager.h"
#include "DockManager.h"
#include "MenuManager.h"
#include "AppWindowListener.h"
#include "StatusBarManager.h"
#include "ToolBarManager.h"
#include "TrayManager.h"
#include "UiManager.h"
#include "WindowManager.h"
#include "QCloseEvent"
#include <QDebug>

namespace QES {
namespace ui {

namespace {

AppWindow* g_shell = nullptr;

} // namespace

AppWindow::AppWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setObjectName(QStringLiteral("AppWindow"));

}

AppWindow::~AppWindow()
{
    // 1. 先通知监听器（快照遍历，允许回调中注销自身）
    const QList<AppWindowListener*> listeners = m_listeners;
    for (int i = 0; i < listeners.size(); ++i) {
        if (listeners.at(i)) {
            listeners.at(i)->onWindowClosing(*this);
        }
    }
    m_listeners.clear();

    // 2. 逆注册顺序销毁管理器：菜单/工具条先于动作仓库销毁
    for (int i = m_managers.size() - 1; i >= 0; --i) {
        UiManager* manager = m_managers.at(i).manager;
        manager->shutdown();
        delete manager;
    }
    m_managers.clear();
}

AppWindow* AppWindow::instance()
{
    if (!g_shell) {
        g_shell = new AppWindow();
    }
    return g_shell;
}

void AppWindow::closeEvent(QCloseEvent* event)
{
    // 关闭否决钩子：任一监听器否决则取消本次关闭（如"最小化到托盘"）
    const QList<AppWindowListener*> listeners = m_listeners;
    for (int i = 0; i < listeners.size(); ++i) {
        if (listeners.at(i) && !listeners.at(i)->onWindowCloseRequested(*this)) {
            event->ignore();
            return;
        }
    }
    QMainWindow::closeEvent(event);
}

void AppWindow::destroyWindow()
{
    delete g_shell;
    g_shell = nullptr;
}

bool AppWindow::addManager(UiManager* manager, const QString& owner)
{
    if (!manager || manager->id().isEmpty()) {
        qWarning() << "AppWindow::addManager 管理器为空或 id 为空";
        return false;
    }
    if (this->manager(manager->id())) {
        qWarning() << "AppWindow::addManager 管理器 id 重复:" << manager->id();
        return false;
    }

    // 注册顺序显式校验：菜单/工具条/托盘都按 action id 引用动作仓库，
    // ActionManager 必须最先注册；否则它们 addAction 取不到 QAction，
    // 界面会静默缺项。内置区域由 UiFrameworkPlugin 保证该顺序。
    if (manager->id() != QStringLiteral("action")
            && !this->manager(QStringLiteral("action"))) {
        qWarning() << "AppWindow::addManager ActionManager 尚未注册，拒绝注册:"
                   << manager->id();
        return false;
    }

    ManagerEntry entry;
    entry.manager = manager;
    entry.owner   = owner;
    m_managers.append(entry);
    return true;
}

UiManager* AppWindow::manager(const QString& id) const
{
    for (int i = 0; i < m_managers.size(); ++i) {
        if (m_managers.at(i).manager->id() == id) {
            return m_managers.at(i).manager;
        }
    }
    return nullptr;
}

QStringList AppWindow::managerIds() const
{
    QStringList ids;
    for (int i = 0; i < m_managers.size(); ++i) {
        ids.append(m_managers.at(i).manager->id());
    }
    return ids;
}

void AppWindow::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return;
    }

    // 1. 所有 manager 清理该 owner 的资源（快照遍历，防重入）
    const QList<ManagerEntry> snapshot = m_managers;
    for (int i = 0; i < snapshot.size(); ++i) {
        if (snapshot.at(i).manager) {
            snapshot.at(i).manager->removeByOwner(owner);
        }
    }

    // 2. 销毁该 owner 注册的 manager 本体（内置 manager owner 为空，不受影响）
    for (int i = m_managers.size() - 1; i >= 0; --i) {
        if (m_managers.at(i).owner == owner) {
            UiManager* manager = m_managers.at(i).manager;
            manager->shutdown();
            m_managers.removeAt(i);
            delete manager;
        }
    }
}

bool AppWindow::addListener(AppWindowListener* listener)
{
    if (!listener || m_listeners.contains(listener)) {
        return false;
    }

    m_listeners.append(listener);

    // AppWindow 已存在即视为就绪：直接回调，插件无需关心加载顺序
    listener->onWindowReady(*this);
    return true;
}

bool AppWindow::removeListener(AppWindowListener* listener)
{
    const int index = m_listeners.indexOf(listener);
    if (index < 0) {
        return false;
    }
    m_listeners.removeAt(index);
    return true;
}

ActionManager* AppWindow::actions() const
{
    return static_cast<ActionManager*>(manager(QStringLiteral("action")));
}

MenuManager* AppWindow::menus() const
{
    return static_cast<MenuManager*>(manager(QStringLiteral("menu")));
}

ToolBarManager* AppWindow::toolBars() const
{
    return static_cast<ToolBarManager*>(manager(QStringLiteral("toolbar")));
}

CentralManager* AppWindow::central() const
{
    return static_cast<CentralManager*>(manager(QStringLiteral("central")));
}

DockManager* AppWindow::docks() const
{
    return static_cast<DockManager*>(manager(QStringLiteral("dock")));
}

StatusBarManager* AppWindow::statusBarManager() const
{
    return static_cast<StatusBarManager*>(manager(QStringLiteral("statusbar")));
}

WindowManager* AppWindow::windowManager() const
{
    return static_cast<WindowManager*>(manager(QStringLiteral("window")));
}

TrayManager* AppWindow::tray() const
{
    return static_cast<TrayManager*>(manager(QStringLiteral("tray")));
}

} // namespace ui
} // namespace QES
