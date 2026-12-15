#include "GenericPlugin2.h"
#include <test.h>
#include <QThread>
GenericPlugin2::GenericPlugin2(QObject *parent)
    : QES::Plugin(parent)
{

}

void GenericPlugin2::init()
{
    // 不需要任何线程代码：创建订阅者时，所属线程没有总线的话
    // 框架会自动创建总线并启动驱动线程，事件由框架送到执行线程

    std::thread([this]{

        qDebug()<<Q_FUNC_INFO<<QThread::currentThreadId();

            m_test2.reset(new Plugin2::TEST2);
    }).detach();


   m_test.reset(new Test);
}

bool GenericPlugin2::isSupported()
{
    return true;
}

bool GenericPlugin2::closed()
{
    m_test.reset();
    return true;
}
