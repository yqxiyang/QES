#include "PluginException.h"
using namespace QES;

PluginException::PluginException(const QString &plgName, const QString &plgErr, int code)
: Exception(QString("plugin [%1]: %2").arg(plgName, plgErr), code)
, m_pluginName(plgName)
, m_pluginError(plgErr) {}

Exception::Exception(const QString &msg, int code)
: std::runtime_error(msg.toStdString())
, m_message(msg), m_code(code) {}
