#include "FramelessPlugin.h"

#include "FramelessManager.h"
#include "TitleBar.h"
#include "AppWindow.h"

#include <QDebug>

void FramelessUiListener::onWindowReady(QES::ui::AppWindow& shell)
{

    // 注册外部 manager：AppWindow 接管所有权，卸载时 removeByOwner 连带回收
    QES::frameless::FramelessManager* manager =
        new QES::frameless::FramelessManager(&shell);
    if (!shell.addManager(manager, ownerName())) {
        delete manager;   // addManager 失败时不接管所有权
        return;
    }

    // 标题栏外观由插件参数驱动
    manager->setResizeBorder(param<int>("resizeBorder", 6));
    QES::frameless::TitleBar* bar = manager->titleBar();
    if (bar) {
        bar->setTitleBarHeight(param<int>("titleBarHeight", 32));
        const QString text = param<QString>("title");
        if (!text.isEmpty()) {
            bar->setTitleText(text);
        }
    }
}

void FramelessUiListener::onWindowClosing(QES::ui::AppWindow& shell)
{
    shell.removeByOwner(ownerName());
}
