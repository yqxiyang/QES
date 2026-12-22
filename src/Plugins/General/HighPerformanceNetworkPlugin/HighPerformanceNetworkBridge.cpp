#include "HighPerformanceNetworkBridge.h"
#include "HighPerformanceNetworkPlugin.h"

#include "NetworkManager.h"

#include <QDebug>

HighPerformanceNetworkBridge::HighPerformanceNetworkBridge(HighPerformanceNetworkPlugin* plugin)
    : QObject(plugin)
    , QES::ServiceModule()
    , m_plugin(plugin)
{
    HPN::NetworkManager* manager = HPN::NetworkManager::instance();

    // 管理器自身的拓扑变化，直接转成 PB 事件
    QObject::connect(manager, &HPN::NetworkManager::transportCreated,
                     this, [this](const QString& name, const QString& type) {
        if (!isAccepting()) {
            return;
        }
        post_netTransportCreated(name, type);
    });
    QObject::connect(manager, &HPN::NetworkManager::transportDestroyed,
                     this, [this](const QString& name) {
        if (!isAccepting()) {
            return;
        }
        post_netTransportDestroyed(name);
    });
}

HighPerformanceNetworkBridge::~HighPerformanceNetworkBridge()
{
    // 所有者应已显式调用 shutdownBridge；这里兜底再调一次，避免漏调时仍有事件进入
    shutdownBridge();
}

void HighPerformanceNetworkBridge::shutdownBridge()
{
    if (!isAccepting()) {
        return;
    }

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
        if (!isAccepting()) {
            return;
        }
        post_netDataReceived(name, data, peerAddress, peerPort);
    });
    QObject::connect(transport, &HPN::INetworkTransport::errorOccurred,
                     this, [this, name](const QString& errorString) {
        if (!isAccepting()) {
            return;
        }
        post_netError(name, errorString);
    });
    QObject::connect(transport, &HPN::INetworkTransport::started,
                     this, [this, name]() {
        if (!isAccepting()) {
            return;
        }
        post_netStarted(name);
    });
    QObject::connect(transport, &HPN::INetworkTransport::stopped,
                     this, [this, name]() {
        if (!isAccepting()) {
            return;
        }
        post_netStopped(name);
    });
}

void HighPerformanceNetworkBridge::restoreFromParams(
        const QMap<QString, HPN::TransportConfig>& params)
{
    if (!isAccepting()) {
        return;
    }

    HPN::NetworkManager* manager = HPN::NetworkManager::instance();
    for (QMap<QString, HPN::TransportConfig>::const_iterator it = params.constBegin();
         it != params.constEnd(); ++it) {
        const QString& name = it.key();
        const HPN::TransportConfig& cfg = it.value();
        if (name.isEmpty() || cfg.transportType.isEmpty()) {
            continue;
        }
        HPN::INetworkTransport* transport = manager->createTransport(cfg.transportType, name);
        if (!transport) {
            qWarning() << "HighPerformanceNetwork: 按配置恢复实例失败"
                       << name << cfg.transportType;
            post_netError(name, QStringLiteral("create transport failed: %1")
                                   .arg(cfg.transportType));
            continue;
        }
        bool needAttach = false;
        {
            QMutexLocker locker(&m_attachedMutex);
            needAttach = !m_attached.contains(name);
            if (needAttach) {
                m_attached.insert(name);
            }
        }
        if (needAttach) {
            attachTransport(name, transport);
        }
        manager->startTransport(name, cfg);
    }
}

// ==================== ON 处理函数 ====================

void HighPerformanceNetworkBridge::onNetCreate(const QString& type,
                                               const QString& instanceName)
{
    qDebug()<<Q_FUNC_INFO<<type<<instanceName;
    if (!isAccepting()) {
        return;
    }

    // 配置优先：params 里已有该 name 时以配置的 transportType 为准；
    // 没有配置则按事件发来的类型创建，实例名即 params 的 key。
    const HPN::TransportConfig param =
            m_plugin ? m_plugin->paramFor(instanceName) : HPN::TransportConfig();
    const QString configuredType = param.transportType;
    const QString effectiveType = configuredType.isEmpty() ? type : configuredType;

    HPN::NetworkManager* manager = HPN::NetworkManager::instance();
    HPN::INetworkTransport* transport = manager->createTransport(effectiveType, instanceName);
    if (!transport) {
        qWarning() << "HighPerformanceNetwork: 创建传输失败" << instanceName << type;
        post_netError(instanceName, QStringLiteral("create transport failed: %1").arg(type));
        return;
    }
    bool needAttach = false;
    {
        QMutexLocker locker(&m_attachedMutex);
        needAttach = !m_attached.contains(instanceName);
        if (needAttach) {
            m_attached.insert(instanceName);
        }
    }
    if (needAttach) {
        attachTransport(instanceName, transport);
    }
}

void HighPerformanceNetworkBridge::onNetDestroy(const QString& instanceName)
{
    if (!isAccepting()) {
        return;
    }
    HPN::NetworkManager::instance()->destroyTransport(instanceName);
    QMutexLocker locker(&m_attachedMutex);
    m_attached.remove(instanceName);
}

void HighPerformanceNetworkBridge::onNetStart(const QString& instanceName,
                                              const HPN::TransportConfig& config)
{
    if (!isAccepting()) {
        return;
    }

    HPN::NetworkManager* manager = HPN::NetworkManager::instance();
    HPN::INetworkTransport* transport = manager->transport(instanceName);
    if (!transport) {
        post_netError(instanceName, QStringLiteral("start transport failed"));
        return;
    }
    if (transport->isRunning()) {
        // 已由配置恢复或上一次事件启动；重复 netStart 不重启（配置是主体）
        return;
    }

    HPN::TransportConfig effective = config;
    if (m_plugin) {
        const HPN::TransportConfig existing = m_plugin->paramFor(instanceName);
        if (!existing.transportType.isEmpty()) {
            // 配置参数优先：忽略事件携带的 config，改用配置里的参数启动
            effective = existing;
        } else {
            // 首次由事件创建：以 name 为 key 把该实例的配置写入 params 并落盘；
            // 类型取创建时的 transport（两段式事件 netCreate/netStart 不需额外暂存）
            HPN::TransportConfig stored = config;
            stored.transportType = transport->transportType();
            m_plugin->upsertParam(instanceName, stored);
        }
    }

    if (!manager->startTransport(instanceName, effective)) {
        post_netError(instanceName, QStringLiteral("start transport failed"));
    }
}

void HighPerformanceNetworkBridge::onNetStop(const QString& instanceName)
{
    if (!isAccepting()) {
        return;
    }
    HPN::NetworkManager::instance()->stopTransport(instanceName);
}

void HighPerformanceNetworkBridge::onNetStopAll()
{
    if (!isAccepting()) {
        return;
    }
    HPN::NetworkManager::instance()->stopAll();
}

void HighPerformanceNetworkBridge::onNetSend(const QString &instanceName, const QByteArray &data)
{
    if (!isAccepting()) {
        return;
    }

    // 服务线程直呼数据面：NetworkManager::send 自带互斥保护，
    // 并把实际发送排队到对应 Transport 的工作线程。
    if (HPN::NetworkManager::instance()->send(instanceName, data) < 0) {
        post_netError(instanceName, QStringLiteral("send failed"));
    }
}
