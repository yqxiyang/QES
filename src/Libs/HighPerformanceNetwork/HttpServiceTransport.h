/**
 * @file    HttpServiceTransport.h
 * @brief   HTTP 服务传输（预留接口）
 * @note    基于第三方 Qt HTTP 库实现 REST API 服务。
 *          当前为接口预留，具体实现在引入三方库后填充。
 */
#ifndef HTTPSERVICETRANSPORT_H
#define HTTPSERVICETRANSPORT_H

#include "INetworkTransport.h"
#include <atomic>
namespace HPN {
/**
 * @brief HTTP 服务传输类（预留）
 * @note  待引入第三方 Qt HTTP 库后实现完整的 REST API 服务能力
 */
class HPN_EXPORT HttpServiceTransport : public INetworkTransport
{
    Q_OBJECT
public:
    explicit HttpServiceTransport(QObject* parent = nullptr);
    ~HttpServiceTransport();

    // INetworkTransport interface
    bool start(const TransportConfig& cfg) override;
    void stop() override;
    bool isRunning() const override;

    qint64 send(const QByteArray& data) override;

    TransportConfig config() const override;
    QString transportType() const override { return QStringLiteral("HTTP"); }

private:
    TransportConfig m_config;
    std::atomic<bool> m_running{false};
};
}

#endif // HTTPSERVICETRANSPORT_H
