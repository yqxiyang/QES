#ifndef QES_LOG_H
#define QES_LOG_H

// ======================================================
// 框架内置日志出口（零 Qt 依赖）
//
// 核心只往这里写日志，默认落到 stderr。
// 需要接入 Qt 或其它日志系统时，调用 setLogHandler() 接管即可，
// 框架其它文件永远不需要 include 任何 Qt 头。
// ======================================================
#include <QDebug>

#define QES_LOGD(...) qDebug(__VA_ARGS__) /*QES::logFormat(QES::LogDebug, __VA_ARGS__)*/
#define QES_LOGW(...) qWarning(__VA_ARGS__)
#define QES_LOGE(...) qCritical(__VA_ARGS__)

#endif // QES_LOG_H
