/**
 * @file    TcpClientTransport.h
 * @brief   TCP 客户端传输实现
 * @note    基于 QTcpSocket 事件驱动，支持自动重连
 */
#ifndef TCPCLIENTTRANSPORT_H
#define TCPCLIENTTRANSPORT_H

#include "INetworkTransport.h"
#include <QTcpSocket>
#include <QTimer>
#include <atomic>

/**
 * @brief TCP Client 传输类
 * @note  连接远端 TCP 服务器，收发数据，断线自动重连
 */
namespace HPN {
class HPN_EXPORT TcpClientTransport : public INetworkTransport
{
    Q_OBJECT
public:
    explicit TcpClientTransport(QObject* parent = nullptr);
    ~TcpClientTransport();

    // INetworkTransport interface
    bool start(const TransportConfig& cfg) override;
    void stop() override;
    bool isRunning() const override;

    qint64 send(const QByteArray& data) override;

    TransportConfig config() const override;
    QString transportType() const override { return TCPClient; }

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onReconnectTimer();

private:
    void connectToHost();

    QTcpSocket*     m_socket = nullptr;
    QTimer*         m_reconnectTimer = nullptr;
    TransportConfig m_config;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_connected{false};
    std::atomic<qint64> m_sentBytes{0};
    std::atomic<qint64> m_recvBytes{0};
};
}
#endif // TCPCLIENTTRANSPORT_H
