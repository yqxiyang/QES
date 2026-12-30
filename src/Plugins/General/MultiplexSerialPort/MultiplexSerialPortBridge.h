#ifndef MULTIPLEXSERIALPORTBRIDGE_H
#define MULTIPLEXSERIALPORTBRIDGE_H

#include <QObject>
#include <QESCore/Module.h>
#include <QESCore/MethodRegistry.h>
#include <QByteArray>
class MultiplexSerialPortBridge : public QObject ,public QES::Module
{
    Q_OBJECT
    QES_CLASS(MultiplexSerialPortBridge)

    ON(sendData ,sendData)

    PB(dataReceived,int ,const QByteArray)



public:

    void sendData(int  C,const QByteArray &D);


    explicit MultiplexSerialPortBridge(QObject *parent = nullptr);
    ~MultiplexSerialPortBridge() override;

signals:

};

#endif // MULTIPLEXSERIALPORTBRIDGE_H
