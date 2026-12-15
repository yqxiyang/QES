#include "FramelessPlugin.h"

#include "FramelessManager.h"
#include "AppWindow.h"

#include <QDebug>

void FramelessUiListener::onWindowReady(QES::ui::AppWindow& shell)
{
    // 注册外部 manager：AppWindow 接管所有权，卸载时 removeByOwner 连带回收
    if (shell.addManager(new QES::frameless::FramelessManager(&shell), ownerName())) {
        qDebug() << "FramelessManager 已注册，无边框窗口生效";
    }
}

void FramelessUiListener::onWindowClosing(QES::ui::AppWindow& shell)
{
    shell.removeByOwner(ownerName());
}
