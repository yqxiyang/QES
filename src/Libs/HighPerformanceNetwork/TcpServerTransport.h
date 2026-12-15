/**
 * @file    TcpServerTransport.h
 * @brief   TCP 服务器传输实现
 * @note    基于 QTcpServer 事件驱动，每新连接创建一个 QTcpSocket 管理
 */
#ifndef TCPSERVERTRANSPORT_H
#define TCPSERVERTRANSPORT_H

#include "INetworkTransport.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QList>
#include <atomic>
namespace HPN {
/**
 * @brief TCP Server 传输类
 * @note  监听指定端口，接受客户端连接，收发数据
 */
class HPN_EXPORT TcpServerTransport : public INetworkTransport
{
    Q_OBJECT
public:
    explicit TcpServerTransport(QObject* parent = nullptr);
    ~TcpServerTransport();

    // INetworkTransport interface
    bool start(const TransportConfig& cfg) override;
    void stop() override;
    bool isRunning() const override;

    qint64 send(const QByteArray& data) override;

    TransportConfig config() const override;
    QString transportType() const override { return  TCPServer; }

private slots:
    void onNewConnection();
    void onReadyRead();
    void onClientDisconnected();

private:
    QTcpServer*     m_server = nullptr;
    QList<QTcpSocket*> m_clients;
    TransportConfig m_config;
    std::atomic<bool> m_running{false};
    std::atomic<qint64> m_sentBytes{0};
    std::atomic<qint64> m_recvBytes{0};
};
}
#endif // TCPSERVERTRANSPORT_H
