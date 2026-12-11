/**
 * @file    SerialWorker.h
 * @brief   单路串口工作对象，封装 QSerialPort 的读写与状态管理
 */

#ifndef SERIALWORKER_H
#define SERIALWORKER_H

#include <QObject>
#include <QSerialPort>
#include <SerialConfig.h>
/**
 * @brief 单路串口工作类
 * @note  每个实例管理一路物理串口，运行在 SerialManager 统一的工作线程中
 */
class SerialWorker : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief 构造函数
     * @param channelId 通道编号
     * @param cfg 串口配置参数
     * @param parent 父对象指针
     */
    explicit SerialWorker(int channelId, const SerialConfig& cfg, QObject *parent = nullptr);

    /** @brief 析构函数，确保串口正确关闭 */
    ~SerialWorker();

    /** @brief 查询串口是否已打开 */
    bool isOpen() const;

    /** @brief 获取当前通道编号 */
    int channelId() const;

public slots:
    /** @brief 打开串口，成功则发射 opened() 信号 */
    bool open();

    /** @brief 关闭串口，成功则发射 closed() 信号 */
    void close();

    /** @brief 向串口写入数据 */
    void sendData(const QByteArray &data);

signals:
    /** @brief 数据接收信号 */
    void dataReceived(int ch, const QByteArray &data);
    /** @brief 错误发生信号 */
    void errorOccurred(int ch, const QString& err);
    /** @brief 串口已打开信号 */
    void opened(int ch);
    /** @brief 串口已关闭信号 */
    void closed(int ch);

private slots:
    /** @brief 读取串口缓冲数据并转发 */
    void onRead();
    /** @brief 处理串口错误 */
    void onError(QSerialPort::SerialPortError err);

private:
    int m_channelId;            /**< 通道编号 */
    SerialConfig m_config;      /**< 串口配置副本 */
    QSerialPort* m_port;        /**< QSerialPort 实例指针 */
};

#endif // SERIALWORKER_H
