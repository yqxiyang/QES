#include "genericplugin.h"
#include <QDebug>
REG(Test)

GenericPlugin::GenericPlugin(QObject *parent)
{
//    ClassList();
}

void GenericPlugin::init()
{
    QES::fwdetail::ClassRegistry creg;
    creg.setName("GenericPlugin");
    qDebug()<<Q_FUNC_INFO  ;
}

bool GenericPlugin::isSupported()
{
    return true;
}

bool GenericPlugin::closed()
{
    return true;
}






Test::~Test(){}


