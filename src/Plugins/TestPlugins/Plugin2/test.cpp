#include "test.h"
#include <Plugin.h>
#include <QThread>
#include <TinyLog/TinyLog.h>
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

void Test::dataReceived(int c, const QByteArray &d)
{
        qDebug()<<Q_FUNC_INFO<<c<<d.toHex(' ');
    TL::logText(d.toHex(' '));
}



namespace Plugin2 {
int TEST2::add(int a, int b)
{
    qDebug()<<Q_FUNC_INFO<<a+b<<QThread::currentThreadId();
    return a+b;
}

TEST2::TEST2() {qDebug()<<Q_FUNC_INFO;
    while (true) {

        for (int cmd = 0; cmd < 0x100; ++cmd) {
            QByteArray d;
            //            post_sendData(cmd,d);
            //            postEvent("sendData",cmd,d);

            //            this->publishEvent()



            QThread::msleep(10);
        }


    }
}
REG(TEST2)
}

REG(Test)
