#include "test.h"
#include <Plugin.h>
#include <QThread>
Test::Test()
{

}

int Test::add(int a, int b)
{
    QThread::msleep(1000);
    qDebug()<<Q_FUNC_INFO<<a+b<<QThread::currentThreadId();

    return a+b;
}

void Test::setText(const QString &txt)
{
    qDebug()<<Q_FUNC_INFO<<txt<<QThread::currentThreadId();
}




int TEST2::add(int a, int b)
{
    qDebug()<<Q_FUNC_INFO<<a+b<<QThread::currentThreadId();
    return a+b;
}

TEST2::TEST2() {qDebug()<<Q_FUNC_INFO;}
REG(TEST2)
REG(Test)
