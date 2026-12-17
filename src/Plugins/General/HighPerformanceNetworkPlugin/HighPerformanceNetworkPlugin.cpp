#include "HighPerformanceNetworkPlugin.h"
#include "HighPerformanceNetworkBridge.h"
#include "NetworkSettingsPage.h"

#include "HighPerformanceNetwork/NetworkManager.h"

#include <QESCore/RuntimeConfig.h>
#include "SettingsPage.h"
#include <QDebug>

HighPerformanceNetworkPlugin::HighPerformanceNetworkPlugin()
    : m_bridge(nullptr)
    , m_settings(nullptr)
{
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

    m_bridge = new HighPerformanceNetworkBridge(this);

    // 挂接"网络"设置页：仅当有已创建的 UDP/TCP 传输时才显示。
    // 无界面模式（ui=false）下 SettingsPlugin 不加载，这里也不装配 UI。
    if (QES::RuntimeConfig::getInstance()->uiEnabled()) {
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
