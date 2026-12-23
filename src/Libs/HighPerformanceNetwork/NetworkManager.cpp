/**
 * @file    NetworkManager.cpp
 * @brief   网络管理器门面实现
 * @note    管理传输实例的生命周期与线程分配，send 跨线程安全。
 *          m_transports 使用 std::map（非 QMap），因 std::map 完整支持
 *          move-only 类型 unique_ptr，QMap 内部拷贝会导致编译失败。
 */
#include "NetworkManager.h"
#include "TransportRegistry.h"
#include "INetworkConfigWidget.h"
#include <QMetaObject>
#include <QCoreApplication>
#include <QDebug>
#include <QTimer>
#include <QThreadPool>
#include <QTime>
namespace HPN {


const char*    UDP      = ("UDP");
const char*    TCPClient= ("TCP_Client");
const char*    TCPServer= ("TCP_Server");
NetworkManager* NetworkManager::instance()
{
    static NetworkManager networkManagerInstance;

    return &networkManagerInstance;
}

NetworkManager::NetworkManager(QObject* parent)
    : QObject(parent)
{
    // 注册内置传输协议
    TransportRegistry::instance().registerBuiltinTransports();
    QTimer::singleShot(0,this,[this]{
        QObject::connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{stopAll();});
    });
}

NetworkManager::~NetworkManager()
{

    // TransportEntry 及其成员通过 unique_ptr 自动析构
    // QThread 子对象由 QObject 父子关系自动清理
}

// ==================== Transport 生命周期 ====================

INetworkTransport* NetworkManager::createTransport(const QString& type, const QString& instanceName)
{

    if (instanceName.isEmpty() ) {
        qWarning() << "NetworkManager::createTransport: 名称为空 ";
        return nullptr;
    }


    std::lock_guard<std::mutex> lock(m_transportsMutex);
    std::map<QString, std::unique_ptr<TransportEntry>>::iterator  it  = m_transports.find(instanceName);
    if( it != m_transports.end())
    {
        auto transport = it->second->transport.get();
        return transport;
    }

    auto transport = TransportRegistry::instance().createTransport(type);
    if (!transport) {
        qWarning() << "NetworkManager::createTransport: 未注册的协议类型:" << type;
        return nullptr;
    }

    auto* rawPtr = transport.get();

    // 为 Transport 创建独立工作线程
    auto* thread = new QThread(this);
    rawPtr->moveToThread(thread);

    // 线程停止时清理 Transport
    QObject::connect(thread, &QThread::finished, rawPtr, [rawPtr]() {
        if (rawPtr->isRunning()) {
            rawPtr->stop();
        }
    });

    thread->start();

    // std::map 支持 move-only 类型，insert/emplace 不会触发拷贝
    auto entry = std::unique_ptr<TransportEntry>(new TransportEntry);
    entry->transport = std::move(transport);
    entry->thread = thread;
    m_transports.emplace(instanceName, std::move(entry));

    emit transportCreated(instanceName, type);
    qDebug() << "NetworkManager: 创建传输实例" << instanceName << "类型:" << type;
    return rawPtr;
}

void NetworkManager::destroyTransport(const QString& instanceName)
{
    std::unique_ptr<TransportEntry> entry;
    {
        std::lock_guard<std::mutex> lock(m_transportsMutex);
        auto it = m_transports.find(instanceName);
        if (it == m_transports.end())
            return;
        // 先在锁内摘除条目：并发 send 拿不到锁即返回 -1，不再触碰此 transport
        entry = std::move(it->second);
        m_transports.erase(it);
    }

    // 阻塞等待放在锁外，避免持锁等待 transport 工作线程
    QMetaObject::invokeMethod(entry->transport.get(), "stop", Qt::BlockingQueuedConnection);

    // 停止并清理工作线程
    if (entry->thread && entry->thread->isRunning()) {
        entry->thread->quit();
        entry->thread->wait(3000);
        entry->thread->deleteLater();
    }

    emit transportDestroyed(instanceName);
    qDebug() << "NetworkManager: 销毁传输实例:" << instanceName;
}

INetworkTransport* NetworkManager::transportUnlocked(const QString& instanceName) const
{
    auto it = m_transports.find(instanceName);
    return (it != m_transports.end()) ? it->second->transport.get() : nullptr;
}

INetworkTransport* NetworkManager::transport(const QString& instanceName) const
{
    std::lock_guard<std::mutex> lock(m_transportsMutex);
    return transportUnlocked(instanceName);
}

QStringList NetworkManager::transportNames() const
{
    std::lock_guard<std::mutex> lock(m_transportsMutex);
    QStringList names;
    for (const auto& pair : m_transports) {
        names.append(pair.first);
    }
    return names;
}

// ==================== 快捷操作 ====================

bool NetworkManager::startTransport(const QString& name, const TransportConfig& cfg)
{
    std::lock_guard<std::mutex> lock(m_transportsMutex);
    auto* t = transportUnlocked(name);
    if (!t) {
        qWarning() << "NetworkManager::startTransport: 实例不存在:" << name;
        return false;
    }

    // 跨线程安全调用（Transport 在工作线程中执行 start）
    bool result = true;
    QMetaObject::invokeMethod(t, [t, cfg]() {
            t->start(cfg);
        }, Qt::QueuedConnection);

    return result;
}

void NetworkManager::stopTransport(const QString& name)
{
    std::lock_guard<std::mutex> lock(m_transportsMutex);
    auto* t = transportUnlocked(name);
    if (t) {
        QMetaObject::invokeMethod(t, "stop", Qt::QueuedConnection);
    }
}

qint64 NetworkManager::send(const QString& name, const QByteArray& data)
{
    std::lock_guard<std::mutex> lock(m_transportsMutex);
    auto* t = transportUnlocked(name);
    if (!t || data.isEmpty())
        return -1;

    // 跨线程安全调用
    qint64 result = 1;
    QMetaObject::invokeMethod(t, [t, data]() {
            t->send(data);
        }, Qt::QueuedConnection);

    return result;
}

void NetworkManager::stopAll()
{
    std::lock_guard<std::mutex> lock(m_transportsMutex);
    for (auto& pair : m_transports) {
        QMetaObject::invokeMethod(pair.second->transport.get(), "stop", Qt::QueuedConnection);
        pair.second.get()->thread->quit();
        pair.second.get()->thread->wait();
    }
}

// ==================== 配置界面工厂 ====================

INetworkConfigWidget* NetworkManager::createConfigWidget(const QString& type, QWidget* parent)
{
    auto it = m_configFactories.find(type);
    if (it != m_configFactories.end() && it.value()) {
        return it.value()(parent);
    }
    qWarning() << "NetworkManager::createConfigWidget: 未注册的配置界面类型:" << type;
    return nullptr;
}

void NetworkManager::registerConfigWidgetFactory(const QString& type,
                                                 std::function<INetworkConfigWidget*(QWidget*)> factory)
{
    if (type.isEmpty() || !factory)
        return;
    m_configFactories.insert(type, std::move(factory));
}
}
