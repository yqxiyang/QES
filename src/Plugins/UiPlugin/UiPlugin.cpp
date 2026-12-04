#include "UiPlugin.h"
#include <QDebug>
#include "Frame.h"


UiPlugin::UiPlugin(QObject *parent)
    : QES::PluginBase(parent)
{
    qDebug()<<Q_FUNC_INFO;
}

void UiPlugin::init()
{

    Frame *f  = new Frame() ;

    f->show();

}

