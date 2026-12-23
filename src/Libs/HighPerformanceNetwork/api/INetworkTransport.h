/**
 * @file    INetworkTransport.h
 * @brief   网络传输统一抽象接口
 */
#ifndef INETWORKTRANSPORT_H
#define INETWORKTRANSPORT_H

#include "HighPerformanceNetwork_global.h"
#include <QObject>
#include <QByteArray>
#include <QString>
#include <QVariantMap>

namespace HPN {
HPN_EXPORT extern const char*   UDP;
HPN_EXPORT extern const char*  TCPServer;
HPN_EXPORT extern const char*  TCPClient;



struct HPN_EXPORT TransportConfig
{
    QString   transportType;
    QString   localAddress;
    quint16   localPort = 0;
    QString   remoteAddress;
    quint16   remotePort = 0;
    int       recvBufferSize = 65536;
    int       sendBufferSize = 65536;
    quint64   maxSendRate = 0;
    QVariantMap extra;
    TransportConfig(){}
    static TransportConfig udp(quint16 localPort, const QString& remoteAddr = QString(),
                               quint16 remotePort = 0)
    {
        TransportConfig cfg;
        cfg.transportType = UDP;
        cfg.localPort = localPort;
        cfg.remoteAddress = remoteAddr;
        cfg.remotePort = remotePort;
        return cfg;
    }

    static TransportConfig tcpServer(quint16 listenPort, const QString& localAddr = QString())
    {
        TransportConfig cfg;
        cfg.transportType = TCPServer;
        cfg.localAddress = localAddr;
        cfg.localPort = listenPort;
        return cfg;
    }

    static TransportConfig tcpClient(const QString& remoteAddr, quint16 remotePort,
                                     const QString& localAddr = QString())
    {
        TransportConfig cfg;
        cfg.transportType = TCPClient;
        cfg.localAddress = localAddr;
        cfg.remoteAddress = remoteAddr;
        cfg.remotePort = remotePort;
        return cfg;
    }
};


class HPN_EXPORT INetworkTransport : public QObject
{
    Q_OBJECT
public:

    explicit INetworkTransport(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~INetworkTransport() {}
public Q_SLOTS:
    virtual bool start(const TransportConfig& cfg) = 0;
    virtual void stop() = 0;
    virtual bool isRunning() const = 0;

    virtual qint64 send(const QByteArray& data) = 0;
    virtual qint64 sendTo(const QString& address, quint16 port, const QByteArray& data)
    {
        Q_UNUSED(address)
        Q_UNUSED(port)
        return send(data);
    }

    virtual TransportConfig config() const = 0;
    virtual QString transportType() const = 0;

signals:
    void dataReceived(const QByteArray& data, const QString& peerAddress, quint16 peerPort);
    void errorOccurred(const QString& errorString);
    void started();
    void stopped();
    void bytesSent(qint64 bytes);
    void bytesReceived(qint64 bytes);
};
}
#endif // INETWORKTRANSPORT_H
