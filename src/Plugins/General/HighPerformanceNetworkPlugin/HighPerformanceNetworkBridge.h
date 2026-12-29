#ifndef HIGHPERFORMANCENETWORKBRIDGE_H
#define HIGHPERFORMANCENETWORKBRIDGE_H

#include <QObject>
#include <QByteArray>
#include <QString>

#include <QESCore/ServiceModule.h>
#include <QESCore/MethodRegistry.h>

#include "HighPerformanceNetwork/INetworkTransport.h"
#include <QMap>
#include <QMutex>
#include <QSet>

class HighPerformanceNetworkPlugin;
/**
 * @brief 高性能网络插件的事件桥
 *
 * 对上只暴露 QES 的 PB/ON 事件接口：
 *   - ON：外部发布命令事件，由本桥转调 NetworkManager；
 *   - PB：网络状态与数据到达时，本桥向外发布通知事件。
 *
 * 网络实现（Transport、线程、socket）仍封装在插件内部，
 * 上层不需要也不应该直接持有 Transport 指针。
 */
class HighPerformanceNetworkBridge : public QObject, public QES::ServiceModule
{
    Q_OBJECT
    QES_CLASS(HighPerformanceNetworkBridge)

    // ==================== ON：命令事件（外部 -> 网络） ====================
    ON(netCreate,  onNetCreate)
    ON(netDestroy, onNetDestroy)
    ON(netStart,   onNetStart)
    ON(netStop,    onNetStop)
    ON(netStopAll, onNetStopAll)
    ON(netSend, onNetSend)
    // ==================== PB：通知事件（网络 -> 外部） ====================
    PB(netTransportCreated,   QString, QString)

    PB(netTransportDestroyed, QString)
    PB(netDataReceived,       QString, QByteArray, QString, quint16)
    PB(netError,              QString, QString)
    PB(netStarted,            QString)
    PB(netStopped,            QString)

public:

public:
    explicit HighPerformanceNetworkBridge(HighPerformanceNetworkPlugin* plugin);
    ~HighPerformanceNetworkBridge() override;

    /// 停止接收事件并断开 Qt 连接；必须在派生类析构前调用
    void shutdownBridge();

    /// 按配置参数恢复实例：创建、挂接信号并启动（配置是主体，同名事件复用）
    void restoreFromParams(const QMap<QString, HPN::TransportConfig>& params);

    // ==================== ON 处理函数 ====================
    void onNetCreate(const QString& type, const QString& instanceName);
    void onNetDestroy(const QString& instanceName);
    void onNetStart(const QString& instanceName, const HPN::TransportConfig& config);
    void onNetStop(const QString& instanceName);
    void onNetStopAll();
    void onNetSend(const QString& instanceName, const QByteArray& data);




private:
    /// 把单个 Transport 的 Qt 信号转成 PB 事件
    void attachTransport(const QString& instanceName, HPN::INetworkTransport* transport);

    HighPerformanceNetworkPlugin* m_plugin;
    mutable QMutex                m_attachedMutex; ///< 保护 m_attached（init 与事件线程并发）
    QSet<QString>                 m_attached;      ///< 已挂接信号的实例，避免重复 connect
};

#endif // HIGHPERFORMANCENETWORKBRIDGE_H
