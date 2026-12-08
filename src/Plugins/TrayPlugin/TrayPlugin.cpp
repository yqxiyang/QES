#include "TrayPlugin.h"

#include "TrayManager.h"

#include "ActionManager.h"
#include "AppWindow.h"

#include <QApplication>
#include <QDebug>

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

TrayUiListener::TrayUiListener(QObject* plugin)
    : m_plugin(plugin)
{
}

QString TrayUiListener::ownerName() const
{
    return m_plugin ? QString::fromLatin1(m_plugin->metaObject()->className())
                    : QStringLiteral("Tray");
}

void TrayUiListener::onWindowReady(QES::ui::AppWindow& window)
{
    if (!QES::tray::TrayManager::isAvailable()) {
        qWarning() << "系统托盘不可用，Tray 插件跳过装配";
        return;
    }

    // 1. 默认动作注册到动作仓库（托盘菜单与主界面可共享引用）
    QES::ui::ActionDesc showWindow;
    showWindow.id      = QStringLiteral("tray.showWindow");
    showWindow.text    = QStringLiteral("显示主窗口");
    showWindow.handler = &onShowWindow;
    window.actions()->addAction(showWindow, ownerName());

    QES::ui::ActionDesc quit;
    quit.id      = QStringLiteral("tray.quit");
    quit.text    = QStringLiteral("退出");
    quit.handler = &onQuit;
    window.actions()->addAction(quit, ownerName());

    // 2. 注册托盘 manager 并装配默认菜单
    QES::tray::TrayManager* tray = new QES::tray::TrayManager(&window);
    if (!window.addManager(tray, ownerName())) {
        delete tray;
        return;
    }

    tray->activate(QString(), QStringLiteral("QES"));
    tray->addAction(QStringLiteral("tray.showWindow"), 10, ownerName());
    tray->addSeparator(20, ownerName());
    tray->addAction(QStringLiteral("tray.quit"), 30, ownerName());
}

void TrayUiListener::onWindowClosing(QES::ui::AppWindow& window)
{
    window.removeByOwner(ownerName());
}

TrayPlugin::TrayPlugin(QObject* parent)
    : QES::Plugin(parent)
    , m_listener(new TrayUiListener(this))
{
    qDebug() << Q_FUNC_INFO;
}

TrayPlugin::~TrayPlugin()
{
    delete m_listener;
    m_listener = nullptr;
}

void TrayPlugin::init()
{
    QES::ui::AppWindow* window = QES::ui::AppWindow::instance();
    if (window) {
        window->addListener(m_listener);
    }
}

bool TrayPlugin::closed()
{
    QES::ui::AppWindow* window = QES::ui::AppWindow::instance();
    if (window) {
        window->removeListener(m_listener);
        window->removeByOwner(QString::fromLatin1(metaObject()->className()));
    }
    return QES::Plugin::closed();
}
