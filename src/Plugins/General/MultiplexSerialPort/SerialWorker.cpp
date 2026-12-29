#include "SerialWorker.h"
#include <QDebug>
SerialWorker::SerialWorker(int channelId, const SerialConfig& cfg, QObject *parent)
    : QObject(parent)
    , m_channelId(channelId)
    , m_config(cfg)
    , m_port(new QSerialPort(this))
{
    m_port->setPortName(cfg.portName);
    m_port->setBaudRate(cfg.baudRate);
    m_port->setDataBits(cfg.dataBits);
//    m_port->setParity(cfg.parity);
    m_port->setStopBits(cfg.stopBits);
//    m_port->setFlowControl(cfg.flow);
        qDebug()<<cfg.portName<<cfg.baudRate;
    connect(m_port, &QSerialPort::readyRead, this, &SerialWorker::onRead,Qt::ConnectionType::DirectConnection);
    connect(m_port, QOverload<QSerialPort::SerialPortError>::of(&QSerialPort::errorOccurred),
            this, &SerialWorker::onError);
}

SerialWorker::~SerialWorker()
{
    close();
}

bool SerialWorker::open()
{
    bool ok = m_port->open(QIODevice::ReadWrite);
    if (ok) emit opened(m_channelId);
    return ok;
}

void SerialWorker::close()
{
    if (m_port->isOpen()) {
        m_port->close();
        emit closed(m_channelId);
    }
}

void SerialWorker::sendData(const QByteArray &data)
{
    if (m_port->isOpen()) {
        m_port->write(data);
//        qDebug()<<data.toHex();
        m_port->flush();
    }
}

void SerialWorker::onRead()
{
    QByteArray data =m_port->readAll();
//    qDebug()<<Q_FUNC_INFO<<data;
    emit dataReceived(m_channelId,data );
}

void SerialWorker::onError(QSerialPort::SerialPortError err)
{
    if (err != QSerialPort::NoError) {

        QString err =  QString("%1 : %2").arg(m_config.portName).arg(m_port->errorString());
        emit errorOccurred(m_channelId, err);
    }
}

bool SerialWorker::isOpen() const { return m_port->isOpen(); }
int SerialWorker::channelId() const { return m_channelId; }
