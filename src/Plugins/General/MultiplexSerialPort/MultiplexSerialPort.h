/**
 * @file    MultiplexSerialPort.h
 * @brief   多路串口模块对外门面类（单例）
 */

#ifndef MULTIPLEXSERIALPORT_H
#define MULTIPLEXSERIALPORT_H

#include "MultiplexSerialPort_global.h"
#include "SerialConfig.h"
#include <QObject>
#include <QList>

/**
 * @brief 多路串口统一访问门面（Facade）
 * @note  单例模式，对上层屏蔽 SerialManager / SerialWorker 内部实现
 */
class MULTIPLEXSERIALPORT_EXPORT MultiplexSerialPort : public QObject
{
    Q_OBJECT
public:

    /** @brief 析构函数 */
    virtual ~MultiplexSerialPort();

    /**
     * @brief 获取全局唯一实例
     * @return 单例指针
     */
    static MultiplexSerialPort *getInstance();

    /**
     * @brief 加载串口配置文件
     * @param path JSON 配置文件路径
     * @return 加载成功返回 true
     */
    bool loadConfig(const QString &path);
    bool loadConfig(const QList<SerialConfig>& configs);
    bool saveConfig(const QString &path) const;

    /**
     * @brief 启动所有串口通道
     * @param path 可选配置文件路径，非空时先加载配置再启动
     * @return 启动成功返回 true
     */
    bool startAll(const QString &path = "");

    /** @brief 停止所有串口通道 */
    void stopAll();

    /**
     * @brief 向指定通道发送数据
     * @param channelId 目标通道编号
     * @param data 待发送字节数组
     * @return 发送成功返回 true
     */
    Q_SLOT bool sendData(int channelId, const QByteArray &data);

    /** @brief 获取所有通道编号列表 */
    QList<int> channelIds() const;

    /** @brief 查询指定通道是否已打开 */
    bool isChannelOpen(int channelId) const;

signals:
    /** @brief 数据接收信号 */
    void sig_dataReceived(int channelId, const QByteArray &data);
    /** @brief 错误发生信号 */
    void sig_errorOccurred(int channelId, const QString &err);
    /** @brief 通道已打开信号 */
    void sig_channelOpened(int channelId);
    /** @brief 通道已关闭信号 */
    void sig_channelClosed(int channelId);
    /** @brief 全部串口加载完成信号 */
    void sig_serialLoaded(bool allSeuccse);
    /** @brief 整个线程已经停止 */
    void sig_workStop();

private:
    /** @brief 私有构造函数，确保单例 */
    explicit MultiplexSerialPort(QObject *parent = nullptr);
    class SerialManager *m_manager;  /**< 串口管理器（PIMPL 隐藏实现） */
};

#endif // MULTIPLEXSERIALPORT_H
