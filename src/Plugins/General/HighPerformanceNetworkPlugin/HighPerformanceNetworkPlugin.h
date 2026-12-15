#ifndef HIGHPERFORMANCENETWORKPLUGIN_H
#define HIGHPERFORMANCENETWORKPLUGIN_H

#include <QESCore/Plugin.h>

class HighPerformanceNetworkBridge;

/**
 * @brief 高性能网络插件入口
 *
 * 插件只负责装配事件桥；网络实例由上层通过 ON 事件按需创建，
 * 插件加载本身不会打开任何端口。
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
};

#endif // HIGHPERFORMANCENETWORKPLUGIN_H
