/**
 * @file    UdpTransport.h
 * @brief   高性能 UDP 传输实现
 * @note    基于 QUdpSocket 事件驱动（零轮询）+ 令牌桶速率控制
 *          对比老版 UdpNetwork：无 select() 轮询，无独立 Timer 线程
 */
#ifndef UDPTRANSPORT_H
#define UDPTRANSPORT_H

#include "INetworkTransport.h"
#include <QUdpSocket>
#include <QElapsedTimer>
#include <atomic>
class QTimer;
/**
 * @brief 令牌桶速率限制器（内联，无线程开销）
 */
namespace HPN {
class RateLimiter
{
public:
    explicit RateLimiter(quint64 bytesPerSec = 0);

    /** @brief 尝试获取发送许可，返回实际可发送字节数 */
    qint64 tryAcquire(qint64 requested);

    /** @brief 更新速率限制 */
    void setRate(quint64 bytesPerSec);

    /** @brief 当前速率 */
    quint64 rate() const { return m_rate; }

private:
    void refill();

    quint64 m_rate;           // bytes/s, 0 = 不限速
    qint64  m_tokens;         // 当前令牌数
    qint64  m_lastRefill;     // 上次填充时间 (usec)
    QElapsedTimer m_timer;
};

/**
 * @brief UDP 传输类
 * @note  事件驱动（QUdpSocket::readyRead），支持单播、广播、多播
 */
class HPN_EXPORT UdpTransport : public INetworkTransport
{
    Q_OBJECT
public:
    explicit UdpTransport(QObject* parent = nullptr);
    ~UdpTransport();

    // INetworkTransport interface
    bool start(const TransportConfig& cfg) override;
    void stop() override;
    bool isRunning() const override;

    qint64 send(const QByteArray& data) override;
    qint64 sendTo(const QString& address, quint16 port, const QByteArray& data) override;

    TransportConfig config() const override;
    QString transportType() const override {  return UDP; }

private slots:
    /** @brief QUdpSocket::readyRead 处理器 */
    void onReadyRead();

    /** @brief 定时发送队列数据（令牌桶驱动） */
    void onSendTimer();

private:
    /** @brief 批量发送（受令牌桶限制） */
    qint64 sendInternal(const QByteArray& data, const QHostAddress& addr, quint16 port);

    QUdpSocket*     m_socket = nullptr;
    TransportConfig m_config;
    std::atomic<bool> m_running{false};
    std::atomic<qint64> m_sentBytes{0};
    std::atomic<qint64> m_recvBytes{0};

    // 速率控制
    RateLimiter m_rateLimiter{0};
    QTimer*     m_sendTimer = nullptr;   // 发送定时器
    QByteArray  m_pendingData;           // 待发送数据
    QHostAddress m_pendingAddr;
    quint16     m_pendingPort = 0;
};
}
#endif // UDPTRANSPORT_H
