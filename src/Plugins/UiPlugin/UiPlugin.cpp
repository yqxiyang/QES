#include "UiPlugin.h"

#include "Shell.h"
#include "StatusBarManager.h"
#include "WindowManager.h"

#include <QDebug>

UiPlugin::UiPlugin(QObject *parent)
    : QES::Plugin(parent)
{
    qDebug() << Q_FUNC_INFO;
}

void UiPlugin::init()
{
    // 宿主只负责把主界面立起来；具体内容由各界面插件通过 ShellListener 贡献
    QES::ui::Shell* shell = QES::ui::Shell::instance();

    shell->windowManager()->setTitle(QStringLiteral("QES"));
    shell->statusBarManager()->showMessage(QStringLiteral("就绪"));
    shell->show();
}
