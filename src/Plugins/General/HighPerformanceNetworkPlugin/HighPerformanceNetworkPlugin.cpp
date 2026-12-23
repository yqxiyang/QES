#include "HighPerformanceNetworkPlugin.h"
#include "HighPerformanceNetworkBridge.h"
#include "NetworkSettingsPage.h"
#include "SettingsPage.h"
#include "HighPerformanceNetwork/NetworkManager.h"

#include <QESCore/ParamFormat.h>
#include <QESCore/RuntimeConfig.h>
#include "SettingsPage.h"
#include <QDebug>
#include <QJsonObject>
#include <QJsonValue>
#include <QStringList>

// ============================================================================
// 复合属性的"格式"扩展点：开发者只需实现 toJson / fromJson，
// 框架在 RuntimeConfig 里按属性类型名查表完成注入与回写。
// ============================================================================
namespace QES {
template <> struct ParamFormat<EndpointMap>
{
    static QJsonValue toJson(const EndpointMap& v)
    {
        QJsonObject root;
        for (EndpointMap::const_iterator it = v.constBegin(); it != v.constEnd(); ++it) {
            root.insert(it.key(), configToJson(it.value()));
        }
        return root;
    }

    static EndpointMap fromJson(const QJsonValue& v)
    {
        EndpointMap result;
        const QJsonObject root = v.toObject();
        for (QJsonObject::const_iterator it = root.constBegin(); it != root.constEnd(); ++it) {
            result.insert(it.key(), configFromJson(it.value().toObject()));
        }
        return result;
    }

private:
    /// TransportConfig -> JSON 对象（name 是外层 key，不进配置内容）
    static QJsonObject configToJson(const HPN::TransportConfig& cfg)
    {
        QJsonObject p;
        if (!cfg.transportType.isEmpty()) {
            p.insert(QStringLiteral("transportType"), cfg.transportType);
        }
        if (!cfg.localAddress.isEmpty()) {
            p.insert(QStringLiteral("localAddress"), cfg.localAddress);
        }
        if (cfg.localPort) {
            p.insert(QStringLiteral("localPort"), static_cast<int>(cfg.localPort));
        }
        if (!cfg.remoteAddress.isEmpty()) {
            p.insert(QStringLiteral("remoteAddress"), cfg.remoteAddress);
        }
        if (cfg.remotePort) {
            p.insert(QStringLiteral("remotePort"), static_cast<int>(cfg.remotePort));
        }
        p.insert(QStringLiteral("recvBufferSize"), cfg.recvBufferSize);
        p.insert(QStringLiteral("sendBufferSize"), cfg.sendBufferSize);
        p.insert(QStringLiteral("maxSendRate"),
                 QJsonValue::fromVariant(
                     QVariant::fromValue<qint64>(static_cast<qint64>(cfg.maxSendRate))));
        if (!cfg.extra.isEmpty()) {
            p.insert(QStringLiteral("extra"), QJsonObject::fromVariantMap(cfg.extra));
        }
        return p;
    }

    /// JSON 对象 -> TransportConfig
    static HPN::TransportConfig configFromJson(const QJsonObject& p)
    {
        HPN::TransportConfig cfg;
        cfg.transportType  = p.value(QStringLiteral("transportType")).toString();
        cfg.localAddress   = p.value(QStringLiteral("localAddress")).toString();
        cfg.localPort      = static_cast<quint16>(p.value(QStringLiteral("localPort")).toInt());
        cfg.remoteAddress  = p.value(QStringLiteral("remoteAddress")).toString();
        cfg.remotePort     = static_cast<quint16>(p.value(QStringLiteral("remotePort")).toInt());
        cfg.recvBufferSize = p.value(QStringLiteral("recvBufferSize")).toInt(cfg.recvBufferSize);
        cfg.sendBufferSize = p.value(QStringLiteral("sendBufferSize")).toInt(cfg.sendBufferSize);
        cfg.maxSendRate    = static_cast<quint64>(
                                 p.value(QStringLiteral("maxSendRate")).toVariant().toLongLong());
        cfg.extra          = p.value(QStringLiteral("extra")).toObject().toVariantMap();
        return cfg;
    }
};
} // namespace QES

// 复合类型只需实现 ParamFormat 特化并登记：宏内部同时完成
// qRegisterMetaType 与 format 注册，类型名取 #Type。
QES_REGISTER_PARAM_FORMAT(EndpointMap)

HighPerformanceNetworkPlugin::HighPerformanceNetworkPlugin()
    : m_bridge(nullptr)
    , m_settings(nullptr)
{
    // 参数默认空 map：配置是主体，init() 启动时按 params 恢复实例；
    // 事件首次创建的新实例由 Bridge 以 name 为 key 补入并写入配置文件。
}

EndpointMap HighPerformanceNetworkPlugin::params() const
{
    QMutexLocker locker(&m_paramsMutex);
    return m_params;
}

void HighPerformanceNetworkPlugin::setParams(const EndpointMap& v)
{
    QMutexLocker locker(&m_paramsMutex);
    m_params = v;
}

HPN::TransportConfig HighPerformanceNetworkPlugin::paramFor(const QString& name) const
{
    QMutexLocker locker(&m_paramsMutex);
    return m_params.value(name);
}

void HighPerformanceNetworkPlugin::upsertParam(const QString& name,
                                               const HPN::TransportConfig& config)
{
    if (name.isEmpty()) {
        return;
    }
    {
        QMutexLocker locker(&m_paramsMutex);
        m_params.insert(name, config);
    }
    // 锁外落盘：savePluginArgs -> collectPluginArgs -> params() 会再次加锁
    QES::RuntimeConfig::getInstance()->savePluginArgs(this, plginName());
}

HighPerformanceNetworkPlugin::~HighPerformanceNetworkPlugin()
{
    if (m_settings) {
        delete m_settings;
        m_settings = nullptr;
    }
    if (m_bridge) {
        m_bridge->shutdownBridge();
        delete m_bridge;
        m_bridge = nullptr;
    }

}

void HighPerformanceNetworkPlugin::init()
{
    // 提前唤醒管理器，完成内置传输协议注册（UDP / TCP_Server / TCP_Client / HTTP）
    HPN::NetworkManager::instance();

    // 参数已由框架在 start() 里经 metaObject() 注入（ParamFormat 还原为强类型）
    const EndpointMap configured = params();
    QStringList desc;
    for (EndpointMap::const_iterator it = configured.constBegin();
         it != configured.constEnd(); ++it) {
        desc << QStringLiteral("%1[%2:%3]")
                    .arg(it.key(), it.value().transportType)
                    .arg(it.value().localPort);
    }
    qDebug() << "HighPerformanceNetwork 参数列表:" << desc;

    // 数据面 Model 继承 ServiceModule：构造时自动绑定服务线程池槽位，
    // netSend 订阅落在后台服务线程，高频发送不再绕 GUI 线程的桥接对象。
    // 控制面桥接仍留在 GUI 线程处理 Qt 信号。
    m_bridge = new HighPerformanceNetworkBridge(this);

    // 配置是主体：params 里已有的实例在插件加载时即恢复并启动；
    // 之后到达的 ON 事件只补充配置里没有的实例，同名实例复用。
    if (autoRestore()) {
        m_bridge->restoreFromParams(configured);
    }

    // 挂接"网络"设置页：仅当有已创建的 UDP/TCP 传输时才显示。
    // 无界面模式（ui=false）下 SettingsPlugin 不加载，这里也不装配 UI。
    if (settingsPageEnabled() && QES::RuntimeConfig::getInstance()->uiEnabled()) {
        m_settings = new NetworkSettingsController(plginName(), this);
    }
    qDebug() << "HighPerformanceNetwork 插件已加载：PB/ON 事件接口就绪";
}

bool HighPerformanceNetworkPlugin::closed()
{
    // 先回收设置页注册，再停事件入口与传输，避免卸载过程中还有回调进来
    if (m_settings) {
        delete m_settings;
        m_settings = nullptr;
    }
    if (m_bridge) {
        m_bridge->shutdownBridge();
        HPN::NetworkManager::instance()->stopAll();
        delete m_bridge;
        m_bridge = nullptr;
    } else {
        HPN::NetworkManager::instance()->stopAll();
    }
    return true;
}
