#include "UiFrameworkPlugin.h"

#include "AppWindow.h"
#include "StatusBarManager.h"
#include "WindowManager.h"
#include "AppWindowListener.h"
#include <QDebug>
#include <ActionManager.h>
#include <DockManager.h>
#include <MenuManager.h>
#include <StatusBarManager.h>
#include <ToolBarManager.h>
#include <TrayManager.h>
#include <CentralManager.h>
using namespace QES::ui ;
class AppListener : public QES::ui::AppWindowListener
{


    // AppWindowListener interface
public:
    void onWindowReady(QES::ui::AppWindow &shell) Q_DECL_OVERRIDE;
};




UiFrameworkPlugin::UiFrameworkPlugin(QObject *parent)
    : QES::ui::UiExtension(parent)
{


//    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();


}

QES::ui::AppWindowListener *UiFrameworkPlugin::createListener()
{
    return new AppListener();
}

void UiFrameworkPlugin::plugindLoaded(){

    // 标题栏被扩展接管（如 Frameless）时才全屏展示；
    // 否则必须保留系统标题栏，否则窗口既没有最小化/最大化/关闭按钮，
    // 也没有拖动区域，看起来就像"窗口原来的内容没了"。
    if (QesApp->windowManager()->hasCustomChrome()) {
        QesApp->showFullScreen();
    } else {
        QesApp->showMaximized();
    }
}

void AppListener::onWindowReady(QES::ui::AppWindow &shell)
{
    // 内置区域与外部扩展共用 addManager 注册机制。
    // 顺序：动作仓库最先（菜单/工具条依赖它），中央区完成唯一一次 setCentralWidget。
    shell.addManager(new ActionManager(&shell));
    shell.addManager(new WindowManager(&shell));
    shell.addManager(new CentralManager(&shell));
    shell.addManager(new DockManager(&shell));
    shell.addManager(new StatusBarManager(&shell));
    shell.addManager(new MenuManager(&shell));
    shell.addManager(new ToolBarManager(&shell));
    shell.addManager(new TrayManager(&shell));   // 内置托盘：默认菜单装配，图标默认不显示

    shell.windowManager()->setTitle(QStringLiteral("QES"));

    shell.statusBarManager()->showMessage(QStringLiteral("就绪"));
}
