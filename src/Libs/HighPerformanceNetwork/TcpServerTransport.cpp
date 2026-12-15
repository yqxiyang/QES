/**
 * @file    TcpServerTransport.cpp
 * @brief   TCP 服务器传输实现
 */
#include "TcpServerTransport.h"
#include "TransportRegistry.h"
namespace HPN {
// 自动注册
static TransportAutoRegisterT<TcpServerTransport> _autoTcpSrv(TCPServer);

TcpServerTransport::TcpServerTransport(QObject* parent)
    : INetworkTransport(parent)
{
}

TcpServerTransport::~TcpServerTransport()
{
    stop();
}

bool TcpServerTransport::start(const TransportConfig& cfg)
{
    if (m_running)
        stop();

    m_config = cfg;

    if (!m_server) {
        m_server = new QTcpServer(this);
        QObject::connect(m_server, &QTcpServer::newConnection,
                         this, &TcpServerTransport::onNewConnection);
    }

    QHostAddress bindAddr = cfg.localAddress.isEmpty()
        ? QHostAddress::AnyIPv4
        : QHostAddress(cfg.localAddress);

    if (!m_server->listen(bindAddr, cfg.localPort)) {
        emit errorOccurred(
            tr("TCP Server listen failed: %1:%2 - %3")
                .arg(cfg.localAddress)
                .arg(cfg.localPort)
                .arg(m_server->errorString()));
        return false;
    }

    m_sentBytes = 0;
    m_recvBytes = 0;
    m_running = true;

    emit started();
    return true;
}

void TcpServerTransport::stop()
{
    if (!m_running)
        return;

    m_running = false;

    // 断开所有客户端
    for (auto* client : m_clients) {
        client->disconnectFromHost();
        client->deleteLater();
    }
    m_clients.clear();

    if (m_server) {
        m_server->close();
    }

    emit stopped();
}

bool TcpServerTransport::isRunning() const
{
    return m_running;
}

qint64 TcpServerTransport::send(const QByteArray& data)
{
    if (!m_running || data.isEmpty())
        return -1;

    qint64 totalSent = 0;
    for (auto* client : m_clients) {
        if (client->state() == QAbstractSocket::ConnectedState) {
            qint64 written = client->write(data);
            if (written > 0) {
                totalSent += written;
            }
        }
    }

    if (totalSent > 0) {
        m_sentBytes += totalSent;
        emit bytesSent(totalSent);
    }
    return totalSent;
}

void TcpServerTransport::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        auto* client = m_server->nextPendingConnection();
        if (client) {
            QObject::connect(client, &QTcpSocket::readyRead,
                             this, &TcpServerTransport::onReadyRead);
            QObject::connect(client, &QTcpSocket::disconnected,
                             this, &TcpServerTransport::onClientDisconnected);

            // 设置缓冲区
            if (m_config.recvBufferSize > 0) {
                client->setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption,
                                         m_config.recvBufferSize);
            }
            if (m_config.sendBufferSize > 0) {
                client->setSocketOption(QAbstractSocket::SendBufferSizeSocketOption,
                                         m_config.sendBufferSize);
            }

            m_clients.append(client);
        }
    }
}

void TcpServerTransport::onReadyRead()
{
    auto* client = qobject_cast<QTcpSocket*>(sender());
    if (!client)
        return;

    QByteArray data = client->readAll();
    if (!data.isEmpty()) {
        m_recvBytes += data.size();
        emit bytesReceived(data.size());
        emit dataReceived(data, client->peerAddress().toString(), client->peerPort());
    }
}

void TcpServerTransport::onClientDisconnected()
{
    auto* client = qobject_cast<QTcpSocket*>(sender());
    if (client) {
        m_clients.removeAll(client);
        client->deleteLater();
    }
}

TransportConfig TcpServerTransport::config() const
{
    return m_config;
}
}
