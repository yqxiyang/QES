#ifndef HIGHPERFORMANCENETWORKPLUGIN_H
#define HIGHPERFORMANCENETWORKPLUGIN_H

#include <QESCore/Plugin.h>
#include <QMap>
#include <QMetaType>
#include <QMutex>
#include <QString>

#include "HighPerformanceNetwork/INetworkTransport.h"

/**
 * @brief 插件参数属性的强类型：以实例 name 为 key，value 直接是该实例的
 *        HPN::TransportConfig。JSON <-> 该类型的转换由
 *        QES::ParamFormat<EndpointMap> 特化实现，插件本身不解析配置。
 */
using EndpointMap = QMap<QString, HPN::TransportConfig>;
Q_DECLARE_METATYPE(EndpointMap)

class HighPerformanceNetworkBridge;
class NetworkIoModule;
class NetworkSettingsController;

/**
 * @brief 高性能网络插件入口
 *
 * 启动时按 params 配置恢复/启动实例（配置是主体）；上层也可通过 ON
 * 事件按需创建补充实例，首次由事件创建的实例会以 name 为 key 写回 params。
 *
 * 同时挂接"网络"设置页：仅当存在已创建的 UDP/TCP 传输时，该页才会
 * 出现在设置对话框中（由 NetworkSettingsController 动态注册/移除）。
 */
class HighPerformanceNetworkPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "HighPerformanceNetworkPlugin.json")

    // 统一参数键 params：框架经 metaObject() 注入/回写，
    // 复合类型由 QES_REGISTER_PARAM_FORMAT(EndpointMap) 登记的 format 处理
    Q_PROPERTY(EndpointMap params READ params WRITE setParams)

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(bool autoRestore READ autoRestore WRITE setAutoRestore)
    Q_PROPERTY(bool settingsPageEnabled READ settingsPageEnabled WRITE setSettingsPageEnabled)
    Q_PROPERTY(QString settingsPageTitle READ settingsPageTitle WRITE setSettingsPageTitle)

public:
    HighPerformanceNetworkPlugin();
    ~HighPerformanceNetworkPlugin() override;

    EndpointMap params() const;
    void setParams(const EndpointMap& v);

    bool autoRestore() const { return m_autoRestore; }
    void setAutoRestore(const bool& v) { m_autoRestore = v; }
    bool settingsPageEnabled() const { return m_settingsPageEnabled; }
    void setSettingsPageEnabled(const bool& v) { m_settingsPageEnabled = v; }
    QString settingsPageTitle() const { return m_settingsPageTitle; }
    void setSettingsPageTitle(const QString& v) { m_settingsPageTitle = v; }

    /// 按 name 取某个实例的配置；不存在返回默认构造的 TransportConfig
    HPN::TransportConfig paramFor(const QString& name) const;
    /// 以 name 为 key 新增/覆盖一个实例配置，并立即回写 QESRuntime.json
    void upsertParam(const QString& name, const HPN::TransportConfig& config);

protected:
    void init() Q_DECL_OVERRIDE;
    bool closed() Q_DECL_OVERRIDE;

private:
    HighPerformanceNetworkBridge* m_bridge;
    NetworkSettingsController*    m_settings;

    mutable QMutex m_paramsMutex;
    EndpointMap  m_params;
private:
    bool       m_autoRestore = true;
    bool       m_settingsPageEnabled = true;
    QString    m_settingsPageTitle = QStringLiteral("网络");
};

#endif // HIGHPERFORMANCENETWORKPLUGIN_H
