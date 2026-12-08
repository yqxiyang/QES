#include "Shell.h"

#include "ActionManager.h"
#include "CentralManager.h"
#include "DockManager.h"
#include "MenuManager.h"
#include "ShellListener.h"
#include "StatusBarManager.h"
#include "ToolBarManager.h"
#include "UiManager.h"
#include "WindowManager.h"

#include <QDebug>

namespace QES {
namespace ui {

namespace {

Shell* g_shell = nullptr;

} // namespace

Shell::Shell(QWidget* parent)
    : QMainWindow(parent)
{
    setObjectName(QStringLiteral("QESShell"));

    // 内置区域与外部扩展共用 addManager 注册机制。
    // 顺序：动作仓库最先（菜单/工具条依赖它），中央区完成唯一一次 setCentralWidget。
    addManager(new ActionManager(this));
    addManager(new WindowManager(this));
    addManager(new CentralManager(this));
    addManager(new DockManager(this));
    addManager(new StatusBarManager(this));
    addManager(new MenuManager(this));
    addManager(new ToolBarManager(this));

    windowManager()->setTitle(QStringLiteral("QES"));
    resize(1280, 800);
}

Shell::~Shell()
{
    // 1. 先通知监听器（快照遍历，允许回调中注销自身）
    const QList<ShellListener*> listeners = m_listeners;
    for (int i = 0; i < listeners.size(); ++i) {
        if (listeners.at(i)) {
            listeners.at(i)->onShellClosing(*this);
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

Shell* Shell::instance()
{
    if (!g_shell) {
        g_shell = new Shell();
    }
    return g_shell;
}

void Shell::destroyShell()
{
    delete g_shell;
    g_shell = nullptr;
}

bool Shell::addManager(UiManager* manager, const QString& owner)
{
    if (!manager || manager->id().isEmpty()) {
        qWarning() << "Shell::addManager 管理器为空或 id 为空";
        return false;
    }
    if (this->manager(manager->id())) {
        qWarning() << "Shell::addManager 管理器 id 重复:" << manager->id();
        return false;
    }

    ManagerEntry entry;
    entry.manager = manager;
    entry.owner   = owner;
    m_managers.append(entry);
    return true;
}

UiManager* Shell::manager(const QString& id) const
{
    for (int i = 0; i < m_managers.size(); ++i) {
        if (m_managers.at(i).manager->id() == id) {
            return m_managers.at(i).manager;
        }
    }
    return nullptr;
}

QStringList Shell::managerIds() const
{
    QStringList ids;
    for (int i = 0; i < m_managers.size(); ++i) {
        ids.append(m_managers.at(i).manager->id());
    }
    return ids;
}

void Shell::removeByOwner(const QString& owner)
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

bool Shell::addListener(ShellListener* listener)
{
    if (!listener || m_listeners.contains(listener)) {
        return false;
    }

    m_listeners.append(listener);

    // Shell 已存在即视为就绪：直接回调，插件无需关心加载顺序
    listener->onShellReady(*this);
    return true;
}

bool Shell::removeListener(ShellListener* listener)
{
    const int index = m_listeners.indexOf(listener);
    if (index < 0) {
        return false;
    }
    m_listeners.removeAt(index);
    return true;
}

ActionManager* Shell::actions() const
{
    return static_cast<ActionManager*>(manager(QStringLiteral("action")));
}

MenuManager* Shell::menus() const
{
    return static_cast<MenuManager*>(manager(QStringLiteral("menu")));
}

ToolBarManager* Shell::toolBars() const
{
    return static_cast<ToolBarManager*>(manager(QStringLiteral("toolbar")));
}

CentralManager* Shell::central() const
{
    return static_cast<CentralManager*>(manager(QStringLiteral("central")));
}

DockManager* Shell::docks() const
{
    return static_cast<DockManager*>(manager(QStringLiteral("dock")));
}

StatusBarManager* Shell::statusBarManager() const
{
    return static_cast<StatusBarManager*>(manager(QStringLiteral("statusbar")));
}

WindowManager* Shell::windowManager() const
{
    return static_cast<WindowManager*>(manager(QStringLiteral("window")));
}

} // namespace ui
} // namespace QES
