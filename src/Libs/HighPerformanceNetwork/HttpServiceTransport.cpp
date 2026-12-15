/**
 * @file    HttpServiceTransport.cpp
 * @brief   HTTP 服务传输实现（预留桩代码）
 * @note    当前仅返回"未实现"错误，等第三方 HTTP 库就位后填充。
 */
#include "HttpServiceTransport.h"
namespace HPN {
HttpServiceTransport::HttpServiceTransport(QObject* parent)
    : INetworkTransport(parent)
{
}

HttpServiceTransport::~HttpServiceTransport()
{
    stop();
}

bool HttpServiceTransport::start(const TransportConfig& cfg)
{
    m_config = cfg;
    // TODO: 集成第三方 HTTP 库后实现
    //   1. 创建 HTTP Server 实例
    //   2. 监听 cfg.localPort
    //   3. 注册路由（通过 cfg.extra）
    m_running = true;
    emit errorOccurred(tr("HTTP Service: 尚未实现，等待第三方 HTTP 库集成"));
    emit started();
    return true;
}

void HttpServiceTransport::stop()
{
    m_running = false;
    // TODO: 释放 HTTP Server 资源
    emit stopped();
}

bool HttpServiceTransport::isRunning() const
{
    return m_running;
}

qint64 HttpServiceTransport::send(const QByteArray& data)
{
    Q_UNUSED(data)
    // TODO: HTTP 响应发送
    emit errorOccurred(tr("HTTP Service: send() 尚未实现"));
    return -1;
}

TransportConfig HttpServiceTransport::config() const
{
    return m_config;
}
}
