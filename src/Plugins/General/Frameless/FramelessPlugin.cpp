#include "FramelessPlugin.h"

#include "FramelessManager.h"
#include "FramelessWindowHelper.h"
#include "TitleBar.h"
#include "AppWindow.h"
#include "ManagerFactoryRegistry.h"
#include <QPushButton>
#include <QDebug>

FramelessUiListener::~FramelessUiListener()
{
    // 插件卸载时撤回工厂，避免全局注册表残留指向已卸载 DLL 的创建函数
    QES::ui::ManagerFactoryRegistry::instance()->unregisterFactory(
                QStringLiteral("frameless"));
}

void FramelessUiListener::onWindowReady(QES::ui::AppWindow& shell)
{
    // 通用无边框窗口的默认外观由插件参数注入（plugins.Frameless.*）
    QES::frameless::FramelessWindowOptions defaults;
    defaults.titleBarHeight = param<int>("defaultTitleBarHeight", 32);
    defaults.resizeBorder   = param<int>("defaultResizeBorder", 6);
    defaults.resizable      = param<bool>("defaultResizable", true);
    QES::frameless::FramelessWindowHelper::instance()->setDefaults(defaults);

    // 外部区域通过 ManagerFactoryRegistry 描述并注册：统一由框架按 order 创建
    // 并挂载到 AppWindow，owner 归属本插件，卸载时随 removeByOwner 连带回收。
    QES::ui::ManagerFactoryRegistry* factories =
            QES::ui::ManagerFactoryRegistry::instance();
    QES::ui::ManagerFactoryDesc desc;
    desc.id      = QStringLiteral("frameless");
    desc.order   = 100;
    desc.factory = [](QES::ui::AppWindow& s) -> QES::ui::UiManager* {
        return new QES::frameless::FramelessManager(&s);
    };
    if (!factories->registerFactory(desc, ownerName())) {
        qWarning() << "Frameless: FramelessManager 工厂注册失败";
        return;
    }
    // 主窗口已就绪时 registerFactory 会立即创建；此处兜底一次确保已挂载
    factories->createAll(shell);
    QES::frameless::FramelessManager* manager =
            static_cast<QES::frameless::FramelessManager*>(
                shell.manager(QStringLiteral("frameless")));
    if (!manager) {
        qWarning() << "Frameless: FramelessManager 未创建";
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
                post_showMode(&shell);
            }

        });

    }
}

void FramelessUiListener::onWindowClosing(QES::ui::AppWindow& shell)
{
    // 摘掉通用窗口的原生过滤器：避免 DLL 卸载后残留消息回调
    QES::frameless::FramelessWindowHelper::instance()->detachAll();
    QES::ui::ManagerFactoryRegistry::instance()->removeByOwner(ownerName());
    shell.removeByOwner(ownerName());
}
