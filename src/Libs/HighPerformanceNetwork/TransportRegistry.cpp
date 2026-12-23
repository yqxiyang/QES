/**
 * @file    TransportRegistry.cpp
 * @brief   网络传输工厂注册表实现
 * @note    内置协议通过各具体传输类的静态 auto-register 或手动调用注册。
 *          registerBuiltinTransports() 在链接所有内置传输后调用，
 *          各具体传输的 .cpp 文件中也通过静态 TransportAutoRegister 自动注册。
 */
#include "TransportRegistry.h"
#include "INetworkTransport.h"

// ==================== TransportRegistry ====================
namespace HPN {
TransportRegistry& TransportRegistry::instance()
{
    static TransportRegistry reg;
    return reg;
}

bool TransportRegistry::registerTransport(const QString& type, TransportFactory factory)
{
    if (type.isEmpty() || !factory)
        return false;
    if (m_factories.contains(type))
        return false;  // 冲突检测，不覆盖已有注册
    m_factories.insert(type, std::move(factory));
    return true;
}

bool TransportRegistry::unregisterTransport(const QString& type)
{
    return m_factories.remove(type) > 0;
}

std::unique_ptr<INetworkTransport> TransportRegistry::createTransport(const QString& type) const
{
    auto it = m_factories.find(type);
    if (it != m_factories.end() && it.value()) {
        return it.value()();
    }
    return nullptr;
}

QStringList TransportRegistry::registeredTypes() const
{
    return m_factories.keys();
}

bool TransportRegistry::hasTransport(const QString& type) const
{
    return m_factories.contains(type);
}

void TransportRegistry::registerBuiltinTransports()
{
    // 内置协议的注册通过各具体 Transport 类 .cpp 文件中的
    // static TransportAutoRegister 自动完成（模块加载时触发），
    // 此处为显式初始化入口，确保所有内置类型均已注册。
    //
    // 具体注册在各 Transport 的 .cpp 末尾：
    //   static TransportAutoRegisterT<UdpTransport>       _autoUdp("UDP");
    //   static TransportAutoRegisterT<TcpServerTransport> _autoTcpSrv("TCP_Server");
    //   static TransportAutoRegisterT<TcpClientTransport> _autoTcpCli("TCP_Client");
    //
    // 外部扩展可在任意位置调用：
    //   TransportRegistry::instance().registerTransport("Custom", factory);
}

void TransportRegistry::clear()
{
    m_factories.clear();
}

// ==================== TransportAutoRegister ====================

TransportAutoRegister::TransportAutoRegister(const QString& type,
                                             TransportRegistry::TransportFactory factory)
    : m_type(type)
{
    TransportRegistry::instance().registerTransport(type, std::move(factory));
}

TransportAutoRegister::~TransportAutoRegister()
{
    TransportRegistry::instance().unregisterTransport(m_type);
}
}
