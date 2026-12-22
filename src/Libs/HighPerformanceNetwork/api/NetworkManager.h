/**
 * @file    NetworkManager.h
 * @brief   高性能网络管理器门面类（单例）
 * @note    管理多协议 Transport 实例的完整生命周期（创建/销毁/启停/收发），
 *          每个 Transport 运行在独立 QThread 上，跨线程调用通过 invokeMethod 安全执行。
 *
 *          使用示例：
 *          @code
 *          auto* mgr = NetworkManager::instance();
 *          mgr->createTransport("UDP", "udp1");
 *          mgr->startTransport("udp1", TransportConfig::udp(5000, "192.168.1.1", 5000));
 *
 *          QObject::connect(mgr->transport("udp1"), &INetworkTransport::dataReceived,
 *                           this, &MyClass::onData);
 *
 *          mgr->send("udp1", QByteArray("hello"));
 *          mgr->stopTransport("udp1");
 *          mgr->destroyTransport("udp1");
 *          @endcode
 */
#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include "HighPerformanceNetwork_global.h"
#include "INetworkTransport.h"
#include <QObject>
#include <QThread>
#include <QStringList>
#include <functional>
#include <memory>
#include <map>
#include <mutex>
namespace HPN {
class INetworkConfigWidget;

/**
 * @brief 网络管理器单例
 * @note  统一管理所有网络传输实例，提供门面式的 API
 */
class HPN_EXPORT NetworkManager : public QObject
{
    Q_OBJECT
public:




    /** @brief 获取全局单例 */
    static NetworkManager* instance();

    /** @brief 构造（使用 instance() 获取单例） */
    explicit NetworkManager(QObject* parent = nullptr);
    virtual ~NetworkManager();

    // ==================== Transport 生命周期 ====================

    /**
     * @brief 创建一个传输实例
     * @param type 协议类型（如 "UDP"、"TCP_Server"）
     * @param instanceName 实例名称（唯一标识）
     * @return 传输实例指针，失败返回 nullptr
     * @note  注意返回的指针不要直接析构，请使用 destroyTransport 释放对应的资源
     */
    INetworkTransport* createTransport(const QString& type, const QString& instanceName);

    /**
     * @brief 销毁传输实例并释放资源
     * @param instanceName 实例名称
     */
    void destroyTransport(const QString& instanceName);

    /**
     * @brief 获取传输实例指针
     * @param instanceName 实例名称
     * @return 传输实例，不存在返回 nullptr
     */
    INetworkTransport* transport(const QString& instanceName) const;

    /** @brief 获取所有传输实例名称列表 */
    QStringList transportNames() const;

    // ==================== 快捷操作 ====================

    /**
     * @brief 启动指定传输
     * @param name 实例名称
     * @param cfg 传输配置
     * @return 启动成功返回 true
     */
    bool startTransport(const QString& name, const TransportConfig& cfg);

    /** @brief 停止指定传输 */
    void stopTransport(const QString& name);

    /**
     * @brief 通过指定传输发送数据
     * @param name 实例名称
     * @param data 待发送数据
     * @return 实际发送字节数，失败返回 -1
     * @note  线程安全，内部通过 invokeMethod 入队到 Transport 线程执行
     */
    qint64 send(const QString& name, const QByteArray& data);

    /** @brief 批量停止所有传输 */
    void stopAll();

    // ==================== 配置界面工厂 ====================

    /**
     * @brief 创建指定协议的配置界面
     * @param type 协议类型
     * @param parent 父窗口
     * @return 配置界面，类型未注册返回 nullptr
     * @note 该函数返回的指针需要调用方自行管理内存，可以传入parent 用QT 的父子对象析构
     */
    INetworkConfigWidget* createConfigWidget(const QString& type, QWidget* parent = nullptr);

    /**
     * @brief 注册配置界面工厂（开闭原则）
     * @param type 协议类型
     * @param factory 配置界面工厂函数
     */
    void registerConfigWidgetFactory(const QString& type,
                                     std::function<INetworkConfigWidget*(QWidget*)> factory);

signals:
    /** @brief Transport 实例创建通知 */
    void transportCreated(const QString& name, const QString& type);

    /** @brief Transport 实例销毁通知 */
    void transportDestroyed(const QString& name);

private:
    /** @brief 内部：Transport 及其工作线程 */
    struct TransportEntry
    {
        std::unique_ptr<INetworkTransport> transport;
        QThread* thread = nullptr;
    };

    /** @brief 无锁查找（调用方须先持有 m_transportsMutex） */
    INetworkTransport* transportUnlocked(const QString& instanceName) const;

    /** @note value 为 unique_ptr，std::map 完整支持 move-only 类型（Qt5 QMap 不支持） */
    std::map<QString, std::unique_ptr<TransportEntry>> m_transports;
    /** @brief 保护 m_transports：控制面在 GUI 写，数据面在具名线程读 */
    mutable std::mutex m_transportsMutex;
    QMap<QString, std::function<INetworkConfigWidget*(QWidget*)>> m_configFactories;
};
}

#endif // NETWORKMANAGER_H
