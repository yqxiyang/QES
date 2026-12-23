/**
 * @file    UdpTransport.cpp
 * @brief   高性能 UDP 传输实现
 * @note    基于 QUdpSocket::readyRead 事件驱动，零轮询；
 *          令牌桶速率限制替代老版的 RealTimer 线程。
 */
#include "UdpTransport.h"
#include "TransportRegistry.h"
#include <QTimer>
#include <QTime>
namespace HPN {
// ==================== 自动注册 ====================
// 模块加载时自动将 UdpTransport 注册到 TransportRegistry
static TransportAutoRegisterT<UdpTransport> _autoUdpRegister(UDP);

// ==================== RateLimiter ====================

RateLimiter::RateLimiter(quint64 bytesPerSec)
    : m_rate(bytesPerSec)
    , m_tokens(0)
    , m_lastRefill(0)
{
    if (bytesPerSec > 0) {
        m_tokens = static_cast<qint64>(bytesPerSec);
    }
    m_timer.start();
}

qint64 RateLimiter::tryAcquire(qint64 requested)
{
    if (m_rate == 0)
        return requested;  // 不限速

    refill();

    qint64 available = qMin(requested, m_tokens);
    if (available > 0) {
        m_tokens -= available;
    }
    return available;
}

void RateLimiter::setRate(quint64 bytesPerSec)
{
    m_rate = bytesPerSec;
    if (bytesPerSec > 0) {
        m_tokens = static_cast<qint64>(bytesPerSec);
    } else {
        m_tokens = 0;
    }
    m_lastRefill = m_timer.nsecsElapsed() / 1000;  // usec
    if (m_timer.isValid()) {
        m_lastRefill = m_timer.nsecsElapsed() / 1000;
    } else {
        m_timer.start();
        m_lastRefill = 0;
    }
}

void RateLimiter::refill()
{
    if (m_rate == 0)
        return;

    qint64 now = m_timer.nsecsElapsed() / 1000;  // usec
    qint64 elapsed = now - m_lastRefill;
    if (elapsed <= 0)
        return;

    // 令牌补充 = 速率 * 时间间隔
    qint64 newTokens = static_cast<qint64>(m_rate) * elapsed / 1000000;
    if (newTokens > 0) {
        m_tokens = qMin(m_tokens + newTokens, static_cast<qint64>(m_rate * 2));
        m_lastRefill = now;
    }
}

// ==================== UdpTransport ====================

UdpTransport::UdpTransport(QObject* parent)
    : INetworkTransport(parent)
{
}

UdpTransport::~UdpTransport()
{
    stop();
}

bool UdpTransport::start(const TransportConfig& cfg)
{
    if (m_running)
        stop();

    m_config = cfg;

    // 1. 创建 QUdpSocket
    if (!m_socket) {
        m_socket = new QUdpSocket(this);
    }

    // 2. 绑定本地地址
    QHostAddress bindAddr = cfg.localAddress.isEmpty()
        ? QHostAddress::AnyIPv4
        : QHostAddress(cfg.localAddress);

    if (!m_socket->bind(bindAddr, cfg.localPort, QUdpSocket::ShareAddress)) {
        emit errorOccurred(
            tr("UDP bind failed: %1:%2 - %3")
                .arg(cfg.localAddress)
                .arg(cfg.localPort)
                .arg(m_socket->errorString()));
        return false;
    }

    // 3. 设置缓冲区
    if (cfg.recvBufferSize > 0) {
        m_socket->setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption,
                                   cfg.recvBufferSize);
    }
    if (cfg.sendBufferSize > 0) {
        m_socket->setSocketOption(QAbstractSocket::SendBufferSizeSocketOption,
                                   cfg.sendBufferSize);
    }

    // 4. 连接事件驱动的 readyRead 信号（零轮询！底层 epoll/IOCP/kqueue）
    QObject::connect(m_socket, &QUdpSocket::readyRead,
                     this, &UdpTransport::onReadyRead,
                     Qt::DirectConnection);

    // 5. 设置速率限制
    m_rateLimiter.setRate(cfg.maxSendRate);

    // 6. 设置发送定时器（当有数据待发送且令牌不足时触发重试）
    if (cfg.maxSendRate > 0) {
        if (!m_sendTimer) {
            m_sendTimer = new QTimer(this);
            QObject::connect(m_sendTimer, &QTimer::timeout,
                             this, &UdpTransport::onSendTimer);
        }
        m_sendTimer->start(1);  // 1ms 粒度
    }

    m_recvBytes = 0;
    m_sentBytes = 0;
    m_running = true;

    emit started();
    return true;
}

void UdpTransport::stop()
{
    if (!m_running)
        return;

    m_running = false;

    if (m_sendTimer) {
        m_sendTimer->stop();
    }

    if (m_socket) {
        QObject::disconnect(m_socket, &QUdpSocket::readyRead,
                            this, &UdpTransport::onReadyRead);
        m_socket->close();
    }

    m_pendingData.clear();

    emit stopped();
}

bool UdpTransport::isRunning() const
{
    return m_running;
}

qint64 UdpTransport::send(const QByteArray& data)
{
    QHostAddress addr = m_config.remoteAddress.isEmpty()
        ? QHostAddress::Broadcast
        : QHostAddress(m_config.remoteAddress);
    return sendInternal(data, addr, m_config.remotePort);
}

qint64 UdpTransport::sendTo(const QString& address, quint16 port, const QByteArray& data)
{
    return sendInternal(data, QHostAddress(address), port);
}

qint64 UdpTransport::sendInternal(const QByteArray& data, const QHostAddress& addr, quint16 port)
{
    if (!m_running || !m_socket || data.isEmpty())
        return -1;

    // 令牌桶速率控制
    qint64 allowed = m_rateLimiter.tryAcquire(data.size());
    if (allowed <= 0) {
        // 速率不足，缓存等待下一次定时触发
        m_pendingData = data;
        m_pendingAddr = addr;
        m_pendingPort = port;
        return 0;
    }


    // 直接发送
    qint64 written = m_socket->writeDatagram(data, addr, port);
    if (written > 0) {
        m_sentBytes += written;
        emit bytesSent(written);
    }
    return written;
}

void UdpTransport::onReadyRead()
{
    if (!m_socket)
        return;

    while (m_socket->hasPendingDatagrams()) {
        QByteArray buffer;
        buffer.resize(static_cast<int>(m_socket->pendingDatagramSize()));

        QHostAddress senderAddr;
        quint16 senderPort = 0;
        qint64 len = m_socket->readDatagram(buffer.data(), buffer.size(),
                                             &senderAddr, &senderPort);
        if (len > 0) {
            buffer.resize(static_cast<int>(len));
            m_recvBytes += len;
            emit bytesReceived(len);
            emit dataReceived(buffer, senderAddr.toString(), senderPort);
        }
    }
}

void UdpTransport::onSendTimer()
{
    if (m_pendingData.isEmpty())
        return;

    qint64 allowed = m_rateLimiter.tryAcquire(m_pendingData.size());
    if (allowed >= m_pendingData.size()) {
        qint64 written = m_socket->writeDatagram(m_pendingData, m_pendingAddr, m_pendingPort);
        if (written > 0) {
            m_sentBytes += written;
            emit bytesSent(written);
        }
        m_pendingData.clear();
    }
    // 否则继续等待下次定时触发
}

TransportConfig UdpTransport::config() const
{
    return m_config;
}
}
