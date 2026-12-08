#include "UiFrameworkPlugin.h"

#include "AppWindow.h"
#include "StatusBarManager.h"
#include "WindowManager.h"

#include <QDebug>

UiFrameworkPlugin::UiFrameworkPlugin(QObject *parent)
    : QES::Plugin(parent)
{
    qDebug() << Q_FUNC_INFO;
}

void UiFrameworkPlugin::init()
{
    // 宿主只负责把主界面立起来；具体内容由各界面插件通过 AppWindowListener 贡献
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();

    shell->windowManager()->setTitle(QStringLiteral("QES"));
    shell->statusBarManager()->showMessage(QStringLiteral("就绪"));
    shell->show();
}
