#include "MultiplexSerialPortBridge.h"
#include "MultiplexSerialPort.h"
#include <QDebug>
void MultiplexSerialPortBridge::sendData(int C, const QByteArray &D)
{
    MultiplexSerialPort::getInstance()->sendData(C,D);
}

MultiplexSerialPortBridge::MultiplexSerialPortBridge(QObject *parent) : QObject(parent)
{
    connect(MultiplexSerialPort::getInstance(),&MultiplexSerialPort::sig_dataReceived,this,[this](int c,QByteArray d){

            post_dataReceived(c,d);

//            qDebug()<<Q_FUNC_INFO<<c<<d;

        },Qt::DirectConnection);
}
