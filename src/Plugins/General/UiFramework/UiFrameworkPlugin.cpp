#include "UiFrameworkPlugin.h"

#include "AppWindow.h"
#include "StatusBarManager.h"
#include "WindowManager.h"
#include "AppWindowListener.h"
#include "ManagerFactoryRegistry.h"
#include <QDebug>
#include <DockManager.h>
#include <MenuManager.h>
#include <StatusBarManager.h>
#include <ToolBarManager.h>
#include <TrayManager.h>
#include <CentralManager.h>
#include <QDebug>
#include <QESCore/Application.h>
#include <QESCore/GuiModule.h>

namespace {



void onQuit(void* context)
{
    Q_UNUSED(context);
    QES::Application::quit();
}

} // namespace

using namespace QES::ui ;
class AppListener : public QES::ui::AppWindowListener, public QES::Module
{
    QES_CLASS(AppListener)

    ON(showMode,showMode)
    // AppWindowListener interface
public:
    void onWindowReady(QES::ui::AppWindow &shell) Q_DECL_OVERRIDE;
    void showMode(void * ctx);
};




UiFrameworkPlugin::UiFrameworkPlugin(QObject *parent)
    : QES::ui::UiExtension(parent)
{


    //    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();


}

QString UiFrameworkPlugin::showMode() const {
    return m_showMode;
}

void UiFrameworkPlugin::setShowMode(const QString &v) {
    m_showMode = v;
}

QES::ui::AppWindowListener *UiFrameworkPlugin::createListener()
{
    listener = new AppListener();
    return listener;
}

void UiFrameworkPlugin::plugindLoaded(){


    listener->showMode(nullptr);
}





void AppListener::onWindowReady(QES::ui::AppWindow &shell)
{
    // 内置区域同样通过 ManagerFactoryRegistry 描述并装配，与外部扩展共用
    // 同一条创建路径（不再直接 new + addManager）；order 保持原有创建顺序，
    // 内置 owner 为空 = 框架资源，不随插件卸载回收。各区域自带动作池，
    // 注册顺序无强依赖，中央区完成唯一一次 setCentralWidget。
    QES::ui::ManagerFactoryRegistry* factories =
            QES::ui::ManagerFactoryRegistry::instance();
    struct BuiltinManagerDesc
    {
        const char* id;
        int order;
        UiManager* (*create)(AppWindow&);
    };
    const BuiltinManagerDesc builtins[] = {
        { "window",    10, [](AppWindow& s) -> UiManager* { return new WindowManager(&s); } },
        { "central",   20, [](AppWindow& s) -> UiManager* { return new CentralManager(&s); } },
        { "dock",      30, [](AppWindow& s) -> UiManager* { return new DockManager(&s); } },
        { "statusbar", 40, [](AppWindow& s) -> UiManager* { return new StatusBarManager(&s); } },
        { "menu",      50, [](AppWindow& s) -> UiManager* { return new MenuManager(&s); } },
        { "toolbar",   60, [](AppWindow& s) -> UiManager* { return new ToolBarManager(&s); } },
        { "tray",      70, [](AppWindow& s) -> UiManager* { return new TrayManager(&s); } },
    };
    for (const BuiltinManagerDesc& b : builtins) {
        ManagerFactoryDesc desc;
        desc.id      = QString::fromLatin1(b.id);
        desc.order   = b.order;
        desc.factory = b.create;
        if (!factories->registerFactory(desc, QString())) {
            qWarning() << "UiFramework: 内置管理器工厂注册失败:" << desc.id;
        }
    }
    // 内置区域创建完成后再做标题/托盘的参数化装配
    factories->createAll(shell);

    TrayManager* tray = shell.tray();   // 内置托盘：默认菜单装配，图标默认不显示





    // 内置默认菜单：显示主窗口 / 退出。
    // owner 为空 = 框架资源，不随业务插件卸载回收；
    // 仅装配菜单，不 activate()——托盘图标默认不显示，由业务显式开启。
    if (TrayManager::isAvailable()) {
        ActionDesc showWindow;
        showWindow.id      = QStringLiteral("tray.showWindow");
        showWindow.text    = QStringLiteral("显示主窗口");
        showWindow.handler = &AppListener::showMode;
        showWindow.context = this;
        tray->createAction(showWindow);

        ActionDesc quit;
        quit.id      = QStringLiteral("tray.quit");
        quit.text    = QStringLiteral("退出");
        quit.handler = &onQuit;
        tray->createAction(quit);

        tray->addAction(QStringLiteral("tray.showWindow"), 10);
        tray->addSeparator(20);
        tray->addAction(QStringLiteral("tray.quit"), 100000);



    }



    shell.windowManager()->setTitle(param<QString>("title", QStringLiteral("QES")));
    shell.statusBarManager()->showMessage(

        param<QString>("statusMessage", QStringLiteral("就绪")),
        param<int>("statusTimeoutMs", 0));

    // 托盘默认不驻留；由 trayEnabled 参数决定是否激活
    if (param<bool>("trayEnabled", false)) {
        shell.tray()->activate(param<QString>("trayIcon",QString()), shell.windowManager()->title());
    }

    // 兜底：在 onWindowReady 之前已注册的外部工厂也在此统一创建
    factories->createAll(shell);
}

void AppListener::showMode(void *ctx)
{
    Q_UNUSED(ctx);
    QesApp->showMode(param<QString>("showMode","maximized"));
}
