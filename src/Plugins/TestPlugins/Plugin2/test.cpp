#include "test.h"
#include <Plugin.h>
#include <QThread>
#include <TinyLog/TinyLog.h>
Test::Test()
{
    post_netCreate("UDP","UDP1");

   HPN::TransportConfig cfg = HPN::TransportConfig::udp(1001,QString("127.0.0.1"));

    post_netStart("UDP1",cfg);
}

int Test::add(int a, int b)
{
    QThread::msleep(1000);
    qDebug()<<Q_FUNC_INFO<<a+b<<QThread::currentThreadId();

    return a+b;
}

void Test::setText(const QString &txt)
{

}

void Test::dataReceived(const QString &txt, QByteArray data, QString ip, quint16 prot)
{
    qDebug()<<Q_FUNC_INFO<<txt<<data.toHex(' ')<<ip <<prot;

    TL::logText(QString("recv :%1  from :(%2) %3:%4").arg(QString::fromLocal8Bit( data.toHex(' '))).arg(txt).arg(ip).arg(QString::number(prot)));
}

//void Test::dataReceived(int c, const QByteArray &d)
//{
//        qDebug()<<Q_FUNC_INFO<<c<<d.toHex(' ');
//    TL::logText(d.toHex(' '));
//}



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
