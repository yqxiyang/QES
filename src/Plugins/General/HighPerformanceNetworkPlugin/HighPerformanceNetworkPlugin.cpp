#include "HighPerformanceNetworkPlugin.h"
#include "HighPerformanceNetworkBridge.h"

#include "HighPerformanceNetwork/NetworkManager.h"

#include <QDebug>

HighPerformanceNetworkPlugin::HighPerformanceNetworkPlugin()
    : m_bridge(nullptr)
{
}

HighPerformanceNetworkPlugin::~HighPerformanceNetworkPlugin()
{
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

    m_bridge = new HighPerformanceNetworkBridge(this);
    qDebug() << "HighPerformanceNetwork 插件已加载：PB/ON 事件接口就绪";
}

bool HighPerformanceNetworkPlugin::closed()
{
    if (m_bridge) {
        // 先停事件入口，再让管理器停掉所有传输，避免卸载过程中还有回调进来
        m_bridge->shutdownBridge();
        HPN::NetworkManager::instance()->stopAll();
        delete m_bridge;
        m_bridge = nullptr;
    } else {
        HPN::NetworkManager::instance()->stopAll();
    }
    return true;
}
