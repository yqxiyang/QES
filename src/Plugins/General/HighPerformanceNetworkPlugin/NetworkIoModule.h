#ifndef NETWORKIOMODULE_H
#define NETWORKIOMODULE_H

#include <QByteArray>
#include <QString>

#include <QESCore/ServiceModule.h>
#include <QESCore/MethodRegistry.h>

/**
 * @brief 网络数据面 Model：高频 netSend 的处理端
 *
 * 继承 ServiceModule：构造时自动从框架服务线程池领取一个槽位，Subscriber
 * 绑定该槽位总线，因此 netSend 事件直接投递到后台服务线程执行，不再经过
 * GUI 线程的桥接对象。
 *
 * 只做数据面转发：调用线程安全的 NetworkManager::send 把数据交给具体
 * Transport 的工作线程。控制面（创建/启停/销毁）仍由
 * HighPerformanceNetworkBridge 在 GUI 线程处理。
 */
class NetworkIoModule : public QES::ServiceModule
{
    QES_CLASS(NetworkIoModule)
    // 数据面订阅：与桥接类共用同一事件名与参数签名
    ON(netSend, onNetSend)

    // 发送失败通知：与桥接类的 netError 同名同签名
    PB(netError, QString, QString)

public:
    NetworkIoModule();
    ~NetworkIoModule() override;

    void onNetSend(const QString& instanceName, const QByteArray& data);
};

#endif // NETWORKIOMODULE_H
