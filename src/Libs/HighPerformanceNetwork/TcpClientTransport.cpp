/**
 * @file    TcpClientTransport.cpp
 * @brief   TCP 客户端传输实现
 */
#include "TcpClientTransport.h"
#include "TransportRegistry.h"
#include <QHostAddress>
// 自动注册
namespace HPN {
static TransportAutoRegisterT<TcpClientTransport> _autoTcpCli(TCPClient);

TcpClientTransport::TcpClientTransport(QObject* parent)
    : INetworkTransport(parent)
{
}

TcpClientTransport::~TcpClientTransport()
{
    stop();
}

bool TcpClientTransport::start(const TransportConfig& cfg)
{
    if (m_running)
        stop();

    m_config = cfg;

    if (!m_socket) {
        m_socket = new QTcpSocket(this);
        QObject::connect(m_socket, &QTcpSocket::connected,
                         this, &TcpClientTransport::onConnected);
        QObject::connect(m_socket, &QTcpSocket::disconnected,
                         this, &TcpClientTransport::onDisconnected);
        QObject::connect(m_socket, &QTcpSocket::readyRead,
                         this, &TcpClientTransport::onReadyRead);
    }

    // 重连定时器
    if (!m_reconnectTimer) {
        m_reconnectTimer = new QTimer(this);
        m_reconnectTimer->setInterval(3000);  // 3 秒重连间隔
        QObject::connect(m_reconnectTimer, &QTimer::timeout,
                         this, &TcpClientTransport::onReconnectTimer);
    }

    m_running = true;
    m_sentBytes = 0;
    m_recvBytes = 0;

    connectToHost();
    return true;
}

void TcpClientTransport::stop()
{
    if (!m_running)
        return;

    m_running = false;

    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
    }

    if (m_socket) {
        m_socket->disconnectFromHost();
    }

    m_connected = false;
    emit stopped();
}

bool TcpClientTransport::isRunning() const
{
    return m_running;
}

qint64 TcpClientTransport::send(const QByteArray& data)
{
    if (!m_connected || !m_socket || data.isEmpty())
        return -1;

    qint64 written = m_socket->write(data);
    if (written > 0) {
        m_sentBytes += written;
        emit bytesSent(written);
    }
    return written;
}

void TcpClientTransport::connectToHost()
{
    if (!m_socket || !m_running)
        return;

    // 设置缓冲区
    if (m_config.recvBufferSize > 0) {
        m_socket->setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption,
                                   m_config.recvBufferSize);
    }
    if (m_config.sendBufferSize > 0) {
        m_socket->setSocketOption(QAbstractSocket::SendBufferSizeSocketOption,
                                   m_config.sendBufferSize);
    }

    QHostAddress remoteAddr(m_config.remoteAddress);
    m_socket->connectToHost(remoteAddr, m_config.remotePort);
}

void TcpClientTransport::onConnected()
{
    m_connected = true;
    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
    }
    emit started();
}

void TcpClientTransport::onDisconnected()
{
    m_connected = false;
    // 自动重连
    if (m_running && m_reconnectTimer) {
        m_reconnectTimer->start();
    }
}

void TcpClientTransport::onReadyRead()
{
    if (!m_socket)
        return;

    QByteArray data = m_socket->readAll();
    if (!data.isEmpty()) {
        m_recvBytes += data.size();
        emit bytesReceived(data.size());
        emit dataReceived(data, m_socket->peerAddress().toString(), m_socket->peerPort());
    }
}

void TcpClientTransport::onReconnectTimer()
{
    if (m_running && !m_connected) {
        connectToHost();
    }
}

TransportConfig TcpClientTransport::config() const
{
    return m_config;
}
}
