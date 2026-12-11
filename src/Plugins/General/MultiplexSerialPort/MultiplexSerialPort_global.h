/**
 * @file    MultiplexSerialPort_global.h
 * @brief   多路串口模块导出宏定义
 * @note    用于动态库导出/导入符号控制
 */
#ifndef MULTIPLEXSERIALPORT_GLOBAL_H
#define MULTIPLEXSERIALPORT_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(MULTIPLEXSERIALPORT_LIBRARY)
#  define MULTIPLEXSERIALPORT_EXPORT Q_DECL_EXPORT  /**< 库编译时导出符号 */
#else
#  define MULTIPLEXSERIALPORT_EXPORT Q_DECL_IMPORT  /**< 库使用时导入符号 */
#endif

#endif // MULTIPLEXSERIALPORT_GLOBAL_H
