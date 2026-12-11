#include "genericplugin.h"
#include <QDebug>

#include <QThread>
namespace Plugin1 {



REG(TEST2)

int TEST2::add(int a, int b){

    qDebug()<<Q_FUNC_INFO<<a+b<<QThread::currentThreadId();

    return a+b;
}


TEST2::TEST2(){}


TEST2::~TEST2(){ qDebug()<<Q_FUNC_INFO;}

}
GenericPlugin::GenericPlugin(QObject *parent)
{
    //    ClassList();
}

void GenericPlugin::init()
{
    new Plugin1::TEST2();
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


