#ifndef HIGHPERFORMANCENETWORKPLUGIN_H
#define HIGHPERFORMANCENETWORKPLUGIN_H

#include <QESCore/Plugin.h>

class HighPerformanceNetworkBridge;
class NetworkSettingsController;

/**
 * @brief 高性能网络插件入口
 *
 * 插件只负责装配事件桥；网络实例由上层通过 ON 事件按需创建，
 * 插件加载本身不会打开任何端口。
 *
 * 同时挂接"网络"设置页：仅当存在已创建的 UDP/TCP 传输时，该页才会
 * 出现在设置对话框中（由 NetworkSettingsController 动态注册/移除）。
 */
class HighPerformanceNetworkPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "HighPerformanceNetworkPlugin.json")

public:
    HighPerformanceNetworkPlugin();
    ~HighPerformanceNetworkPlugin() override;

protected:
    void init() Q_DECL_OVERRIDE;
    bool closed() Q_DECL_OVERRIDE;

private:
    HighPerformanceNetworkBridge* m_bridge;
    NetworkSettingsController*    m_settings;
};

#endif // HIGHPERFORMANCENETWORKPLUGIN_H
