#include "MultiplexSerialPort.h"
#include <SerialManager.h>


MultiplexSerialPort::MultiplexSerialPort(QObject *parent):QObject(parent)
{
    m_manager = new  SerialManager();

    connect(m_manager, &SerialManager::dataReceived, this, &MultiplexSerialPort::sig_dataReceived,Qt::ConnectionType::DirectConnection);
    connect(m_manager, &SerialManager::errorOccurred, this, &MultiplexSerialPort::sig_errorOccurred,Qt::ConnectionType::DirectConnection);
    connect(m_manager, &SerialManager::channelOpened, this, &MultiplexSerialPort::sig_channelOpened,Qt::ConnectionType::DirectConnection);
    connect(m_manager,&SerialManager::channelClosed,this,&MultiplexSerialPort::sig_channelClosed,Qt::ConnectionType::DirectConnection);
    connect(m_manager,&SerialManager::serialLoaded,this,&MultiplexSerialPort::sig_serialLoaded,Qt::ConnectionType::DirectConnection);
    connect(m_manager,&SerialManager::workStop,this,&MultiplexSerialPort::sig_workStop,Qt::ConnectionType::DirectConnection);
}

MultiplexSerialPort::~MultiplexSerialPort()
{
    if(m_manager)
    {
        delete m_manager;
        m_manager = nullptr;
    }
}

MultiplexSerialPort *MultiplexSerialPort::getInstance()
{
    static  MultiplexSerialPort p;
    return  &p;
}

bool MultiplexSerialPort::loadConfig(const QString &path)
{
    return  m_manager->loadConfig(path);
}

bool MultiplexSerialPort::loadConfig(const QList<SerialConfig>& configs)
{
    return  m_manager->loadConfig(configs);
}

bool MultiplexSerialPort::saveConfig(const QString &path) const
{
    return  m_manager->saveConfig(path);
}

bool MultiplexSerialPort::startAll(const QString &path)
{
    return  m_manager->startAll(path);
}

void MultiplexSerialPort::stopAll()
{
    return  m_manager->SystemConfigWidget();
}

bool MultiplexSerialPort::sendData(int channelId, const QByteArray &data)
{
    return m_manager->sendData(channelId,data);
}

QList<int> MultiplexSerialPort::channelIds() const
{
    return m_manager->channelIds();
}

bool MultiplexSerialPort::isChannelOpen(int channelId) const
{
    return  m_manager->isChannelOpen(channelId);
}
