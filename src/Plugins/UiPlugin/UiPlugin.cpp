#include "UiPlugin.h"

#include "ActionManager.h"
#include "DockManager.h"
#include "Shell.h"

#include <QDebug>

UiPlugin::UiPlugin(QObject *parent)
    : QES::Plugin(parent)
{
    qDebug() << Q_FUNC_INFO;
}

void UiPlugin::init()
{
    QES::ui::Shell* shell = QES::ui::Shell::instance();

//    // 宿主只负责把主界面立起来；具体内容由各界面插件在 onActivate() 里贡献
//    shell->actions()->addCategory(QStringLiteral("shell.system"),
//                                  QStringLiteral("系统"),
//                                  QES::ui::PlaceMenu | QES::ui::PlaceToolBar,
//                                  0);
    shell->setStatusText(QStringLiteral("就绪"));
    shell->show();
}
