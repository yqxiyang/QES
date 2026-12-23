/**
 * @file    TransportRegistry.h
 * @brief   网络传输工厂注册表（开闭原则核心）
 */
#ifndef TRANSPORTREGISTRY_H
#define TRANSPORTREGISTRY_H

#include "HighPerformanceNetwork_global.h"
#include <QString>
#include <QMap>
#include <QStringList>
#include <functional>
#include <memory>
namespace HPN {
class INetworkTransport;

class HPN_EXPORT TransportRegistry
{
public:
    using TransportFactory = std::function<std::unique_ptr<INetworkTransport>()>;

    static TransportRegistry& instance();

    bool registerTransport(const QString& type, TransportFactory factory);
    bool unregisterTransport(const QString& type);
    std::unique_ptr<INetworkTransport> createTransport(const QString& type) const;
    QStringList registeredTypes() const;
    bool hasTransport(const QString& type) const;
    void registerBuiltinTransports();
    void clear();

private:
    TransportRegistry() = default;
    ~TransportRegistry() = default;
    TransportRegistry(const TransportRegistry&) = delete;
    TransportRegistry& operator=(const TransportRegistry&) = delete;

    QMap<QString, TransportFactory> m_factories;
};

class HPN_EXPORT TransportAutoRegister
{
public:
    TransportAutoRegister(const QString& type, TransportRegistry::TransportFactory factory);
    ~TransportAutoRegister();

private:
    QString m_type;
};

template<typename T>
class TransportAutoRegisterT
{
public:
    explicit TransportAutoRegisterT(const QString& type)
        : m_register(type, []() { return std::unique_ptr<T>(new T()); }) {}

private:
    TransportAutoRegister m_register;
};
}
#endif // TRANSPORTREGISTRY_H
