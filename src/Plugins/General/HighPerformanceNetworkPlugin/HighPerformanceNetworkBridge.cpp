#include "HighPerformanceNetworkBridge.h"

#include "HighPerformanceNetwork/NetworkManager.h"

#include <QDebug>

HighPerformanceNetworkBridge::HighPerformanceNetworkBridge(QObject* parent)
    : QObject(parent)
    , m_shutdown(false)
{
    HPN::NetworkManager* manager = HPN::NetworkManager::instance();

    // 管理器自身的拓扑变化，直接转成 PB 事件
    QObject::connect(manager, &HPN::NetworkManager::transportCreated,
                     this, [this](const QString& name, const QString& type) {
        if (m_shutdown) {
            return;
        }
        post_netTransportCreated(name, type);
    });
    QObject::connect(manager, &HPN::NetworkManager::transportDestroyed,
                     this, [this](const QString& name) {
        if (m_shutdown) {
            return;
        }
        post_netTransportDestroyed(name);
    });
}

HighPerformanceNetworkBridge::~HighPerformanceNetworkBridge()
{
    // shutdownBridge 应由所有者（插件）在派生类析构前显式调用；
    // 这里兜底再调一次，避免漏调时仍有事件进入。
    shutdownBridge();
}

void HighPerformanceNetworkBridge::shutdownBridge()
{
    if (m_shutdown) {
        return;
    }
    m_shutdown = true;

    // 先禁掉自家事件入口，再断开所有 Qt 连接
    QES::Subscriber::shutdown();
    QObject::disconnect(this, nullptr, nullptr, nullptr);
}

void HighPerformanceNetworkBridge::attachTransport(const QString& instanceName,
                                                   HPN::INetworkTransport* transport)
{
    if (!transport) {
        return;
    }

    const QString name = instanceName;

    // Transport 运行在独立工作线程，这里用队列连接把信号送回桥所在线程，
    // 再由 PB 事件交给 EventBus 分发，避免跨线程直接回调业务。
    QObject::connect(transport, &HPN::INetworkTransport::dataReceived,
                     this, [this, name](const QByteArray& data,
                                        const QString& peerAddress, quint16 peerPort) {
        if (m_shutdown) {
            return;
        }
        post_netDataReceived(name, data, peerAddress, peerPort);
    });
    QObject::connect(transport, &HPN::INetworkTransport::errorOccurred,
                     this, [this, name](const QString& errorString) {
        if (m_shutdown) {
            return;
        }
        post_netError(name, errorString);
    });
    QObject::connect(transport, &HPN::INetworkTransport::started,
                     this, [this, name]() {
        if (m_shutdown) {
            return;
        }
        post_netStarted(name);
    });
    QObject::connect(transport, &HPN::INetworkTransport::stopped,
                     this, [this, name]() {
        if (m_shutdown) {
            return;
        }
        post_netStopped(name);
    });
}

// ==================== ON 处理函数 ====================

void HighPerformanceNetworkBridge::onNetCreate(const QString& type,
                                               const QString& instanceName)
{
    if (m_shutdown) {
        return;
    }

    HPN::NetworkManager* manager = HPN::NetworkManager::instance();
    HPN::INetworkTransport* transport = manager->createTransport(type, instanceName);
    if (!transport) {
        qWarning() << "HighPerformanceNetwork: 创建传输失败" << instanceName << type;
        post_netError(instanceName, QStringLiteral("create transport failed: %1").arg(type));
        return;
    }
    attachTransport(instanceName, transport);
}

void HighPerformanceNetworkBridge::onNetDestroy(const QString& instanceName)
{
    if (m_shutdown) {
        return;
    }
    HPN::NetworkManager::instance()->destroyTransport(instanceName);
}

void HighPerformanceNetworkBridge::onNetStart(const QString& instanceName,
                                              const HPN::TransportConfig& config)
{
    if (m_shutdown) {
        return;
    }

    if (!HPN::NetworkManager::instance()->startTransport(instanceName, config)) {
        post_netError(instanceName, QStringLiteral("start transport failed"));
    }
}

void HighPerformanceNetworkBridge::onNetStop(const QString& instanceName)
{
    if (m_shutdown) {
        return;
    }
    HPN::NetworkManager::instance()->stopTransport(instanceName);
}

void HighPerformanceNetworkBridge::onNetSend(const QString& instanceName,
                                             const QByteArray& data)
{
    if (m_shutdown) {
        return;
    }

    if (HPN::NetworkManager::instance()->send(instanceName, data) < 0) {
        post_netError(instanceName, QStringLiteral("send failed"));
    }
}

void HighPerformanceNetworkBridge::onNetStopAll()
{
    if (m_shutdown) {
        return;
    }
    HPN::NetworkManager::instance()->stopAll();
}
