/**
 * @file    HighPerformanceNetwork_global.h
 * @brief   高性能网络模块导出宏定义
 */
#ifndef HIGHPERFORMANCENETWORK_GLOBAL_H
#define HIGHPERFORMANCENETWORK_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(HPN_LIBRARY)
#  define HPN_EXPORT Q_DECL_EXPORT
#else
#  define HPN_EXPORT Q_DECL_IMPORT
#endif

#endif // HIGHPERFORMANCENETWORK_GLOBAL_H
