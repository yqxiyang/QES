#include "MultiplexSerialPortBridge.h"
#include "MultiplexSerialPort.h"
#include "SerialDataHandlerRegistry.h"
#include <QDebug>

namespace {
const char kHandlerId[] = "MultiplexSerialPort.bus";
const char kOwner[]     = "MultiplexSerialPort";
}

void MultiplexSerialPortBridge::sendData(int C, const QByteArray &D)
{
    MultiplexSerialPort::getInstance()->sendData(C,D);
}

MultiplexSerialPortBridge::MultiplexSerialPortBridge(QObject *parent) : QObject(parent)
{
    // 通过串口数据处理注册表订阅各通道数据，再以总线事件对外广播；
    // 不再直接连接 MultiplexSerialPort 的内部信号，外部插件也可按同一接口订阅。
    QES::serial::SerialDataHandlerDesc desc;
    desc.id          = QString::fromLatin1(kHandlerId);
    desc.description = QStringLiteral("把串口通道数据转发为总线事件 dataReceived");
    desc.handler     = [this](int c, const QByteArray& d) {
        post_dataReceived(c, d);
    };
    QES::serial::SerialDataHandlerRegistry::instance()->registerHandler(
                desc, QString::fromLatin1(kOwner));
}

MultiplexSerialPortBridge::~MultiplexSerialPortBridge()
{
    QES::serial::SerialDataHandlerRegistry::instance()->unregisterHandler(
                QString::fromLatin1(kHandlerId));
}
