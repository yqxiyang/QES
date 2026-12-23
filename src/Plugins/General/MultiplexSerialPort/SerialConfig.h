/**
 * @file    SerialConfig.h
 * @brief   串口配置数据结构定义
 */

#ifndef SERIALCONFIG_H
#define SERIALCONFIG_H
#include <QString>
#include <QtSerialPort/QSerialPort>

/**
 * @brief 串口通道配置结构体
 * @note  用于从JSON配置文件反序列化，每路串口对应一个实例
 */
struct SerialConfig
{
    int     channelId;                          /**< 通道编号，唯一标识一路串口 */
    QString portName;                           /**< 串口设备名，如 /dev/ttyUSB0 或 COM3 */
    int     baudRate = 9600;                    /**< 波特率，默认 9600 */
    QSerialPort::DataBits dataBits = QSerialPort::Data8;       /**< 数据位，默认 8 位 */
    QSerialPort::Parity parity = QSerialPort::NoParity;        /**< 校验位，默认无校验 */
    QSerialPort::StopBits stopBits = QSerialPort::OneStop;     /**< 停止位，默认 1 位 */
    QSerialPort::FlowControl flow = QSerialPort::NoFlowControl;/**< 流控，默认无流控 */
    bool    enable = true;                      /**< 是否启用该通道，默认启用 */
};

#endif // SERIALCONFIG_H
