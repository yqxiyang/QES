/**
 * @file    SerialManager.h
 * @brief   多路串口管理器，负责配置加载、线程调度与信号汇聚
 */

#ifndef SERIALMANAGER_H
#define SERIALMANAGER_H

#include <QObject>
#include <QThread>
#include <QMap>
#include <SerialConfig.h>

class SerialWorker;

/**
 * @brief 多路串口管理器
 * @note  所有 SerialWorker 运行在同一个独立工作线程中，通过信号槽向外部转发事件
 */
class SerialManager : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief 构造函数
     * @param parent 父对象指针
     */
    explicit SerialManager(QObject *parent = nullptr);

    /** @brief 析构函数，安全退出工作线程并清理所有 Worker */
    virtual ~SerialManager();

    /**
     * @brief 从 JSON 文件加载串口配置
     * @param path 配置文件路径
     * @return 加载成功返回 true
     */
    bool loadConfig(const QString &path);
    bool loadConfig(const QList<SerialConfig>& configs);

    /**
     * @brief 将当前配置反向写入 JSON 文件
     * @param path 配置文件路径
     * @return 写入成功返回 true
     */
    bool saveConfig(const QString &path) const;

    /**
     * @brief 启动所有串口通道
     * @param path 可选配置文件路径，非空时先调用 loadConfig()
     * @return 启动成功返回 true
     */
    bool startAll(const QString &path);

    /** @brief 停止所有串口通道并退出工作线程 */
    void SystemConfigWidget();

    /**
     * @brief 向指定通道发送数据
     * @param channelId 目标通道编号
     * @param data 待发送数据
     * @return 通道存在返回 true
     * @note  通过 QMetaObject::invokeMethod 跨线程调用，保证线程安全
     */
    bool sendData(int channelId, const QByteArray &data);

    /** @brief 获取当前管理的所有通道编号列表 */
    QList<int> channelIds() const;

    /** @brief 查询指定通道是否已打开 */
    bool isChannelOpen(int channelId) const;

signals:
    /** @brief 数据接收信号，由 SerialWorker 逐级转发 */
    void dataReceived(int ch, const QByteArray &data);
    /** @brief 错误发生信号 */
    void errorOccurred(int ch, const QString &err);
    /** @brief 通道已打开信号 */
    void channelOpened(int ch);
    /** @brief 通道已关闭信号 */
    void channelClosed(int ch);
    /** @brief 全部串口加载完毕信号 */
    void serialLoaded(bool allSeuccse);
    /** @brief 整个线程已经停止 */
    void workStop();

private:
    /** @brief 根据已加载配置创建 SerialWorker 实例并启动 */
    void createWorkers();
    /** @brief 销毁所有 SerialWorker 实例 */
    void clearWorkers();

private:
    QList<SerialConfig> m_configList;        /**< 已加载的串口配置列表 */
    QThread* m_workerThread;                 /**< 统一工作线程，所有 Worker 运行于此 */
    QMap<int, SerialWorker*> m_workerMap;    /**< 通道编号 -> SerialWorker 映射表 */
    QString configPath;
};

#endif // SERIALMANAGER_H
