#ifndef QES_LOG_H
#define QES_LOG_H

// ======================================================
// 框架内置日志出口（零 Qt 依赖）
//
// 核心只往这里写日志，默认落到 stderr。
// 需要接入 Qt 或其它日志系统时，调用 setLogHandler() 接管即可，
// 框架其它文件永远不需要 include 任何 Qt 头。
// ======================================================

#include <cstdarg>
#include <cstdio>
#include <string>

namespace QES {

enum LogLevel
{
    LogDebug = 0,
    LogWarning = 1,
    LogError = 2
};

typedef void (*LogHandler)(LogLevel level, const char* message);

inline LogHandler& logHandlerSlot()
{
    static LogHandler handler = 0;
    return handler;
}

/// 安装日志出口，传 0 恢复默认的 stderr 输出
inline void setLogHandler(LogHandler handler)
{
    logHandlerSlot() = handler;
}

inline void logMessage(LogLevel level, const std::string& message)
{
    LogHandler handler = logHandlerSlot();
    if (handler) {
        handler(level, message.c_str());
        return;
    }

    const char* tag = "[QES]";
    if (level == LogWarning) {
        tag = "[QES][warn]";
    } else if (level == LogError) {
        tag = "[QES][error]";
    }
    std::fprintf(stderr, "%s %s\n", tag, message.c_str());
}

inline void logFormat(LogLevel level, const char* format, ...)
{
    char buffer[1024];

    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    logMessage(level, std::string(buffer));
}

} // namespace QES

#define QES_LOGD(...) QES::logFormat(QES::LogDebug, __VA_ARGS__)
#define QES_LOGW(...) QES::logFormat(QES::LogWarning, __VA_ARGS__)
#define QES_LOGE(...) QES::logFormat(QES::LogError, __VA_ARGS__)

#endif // QES_LOG_H
