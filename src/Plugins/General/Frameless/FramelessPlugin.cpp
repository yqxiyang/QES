#include "FramelessPlugin.h"

#include "FramelessManager.h"
#include "FramelessWindowHelper.h"
#include "TitleBar.h"
#include "AppWindow.h"
#include <QPushButton>
#include <QDebug>

void FramelessUiListener::onWindowReady(QES::ui::AppWindow& shell)
{
    // 通用无边框窗口的默认外观由插件参数注入（plugins.Frameless.*）
    QES::frameless::FramelessWindowOptions defaults;
    defaults.titleBarHeight = param<int>("defaultTitleBarHeight", 32);
    defaults.resizeBorder   = param<int>("defaultResizeBorder", 6);
    defaults.resizable      = param<bool>("defaultResizable", true);
    QES::frameless::FramelessWindowHelper::instance()->setDefaults(defaults);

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
        bar->setTitleAlignment(Qt::AlignCenter);
        bar->setTitleBarHeight(param<int>("titleBarHeight", 32));
        QPushButton* maxBtn = bar->systemButton(QES::frameless::TitleBar::Maximize);
        maxBtn->disconnect();
        QObject::connect(maxBtn,&QPushButton::clicked,[this,&shell]{
            bool isMaximized = shell.isMaximized() || shell.isFullScreen();
            if(isMaximized){
                shell.showNormal();
            }
            else{
//                shell.showFullScreen();
                post_showMode(&shell);
            }

        });

    }
}

void FramelessUiListener::onWindowClosing(QES::ui::AppWindow& shell)
{
    // 摘掉通用窗口的原生过滤器：避免 DLL 卸载后残留消息回调
    QES::frameless::FramelessWindowHelper::instance()->detachAll();
    shell.removeByOwner(ownerName());
}
