#ifndef PLUGINEXCEPTION_H
#define PLUGINEXCEPTION_H

#include <stdexcept>
#include <string>
#include <QString>

namespace QES {


class Exception : public std::runtime_error
{
public:
    explicit Exception(const QString& msg, int code = -1);

    const QString& message() const noexcept { return m_message; }
    int code() const noexcept { return m_code; }

private:
    QString m_message;
    int m_code;
};





class PluginException : public Exception
{
public:
    enum Code {
        Generic = 0,
        PluginNoLoad,
        PluginLoadFailed,
        PluginNotSupported,
        PluginInitFailed,
        PluginAbiMismatch,
        };

    using Exception::Exception;   // 继承 (QString, int) 构造

    // 便捷构造：拼一条消息，默认码是 PluginLoadFailed
    PluginException(const QString& plgName,
        const QString& plgErr,
        int code = PluginLoadFailed);

    const QString& pluginName()  const noexcept { return m_pluginName; }
    const QString& pluginError() const noexcept { return m_pluginError; }

private:
    QString m_pluginName;
    QString m_pluginError;
};
}
#if !defined(QESPLG_THROW)
#define QESPLG_THROW(NAME, CTX, CODE) \
    throw ::QES::PluginException(  \
        (NAME),                    \
        QStringLiteral("%1 in %2:%3").arg((CTX)).arg(__FILE__).arg(__LINE__), \
        (CODE))
#endif

#endif // PLUGINEXCEPTION_H
