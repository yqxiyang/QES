#ifndef MULTIPLEXSERIALPORTPLUGIN_H
#define MULTIPLEXSERIALPORTPLUGIN_H
#include <QESCore/Plugin.h>
#include <QVariantList>
#include <QString>
class MultiplexSerialPortBridge;
class MultiplexSerialPortPlugin :  public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "MultiplexSerialPortPlugin.json")

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(QString configPath READ configPath WRITE setConfigPath)
    Q_PROPERTY(bool autoStart READ autoStart WRITE setAutoStart)

public:
    MultiplexSerialPortPlugin();

    QString configPath() const { return m_configPath; }
    void setConfigPath(const QString& v) { m_configPath = v; }
    bool autoStart() const { return m_autoStart; }
    void setAutoStart(const bool& v) { m_autoStart = v; }

    // Plugin interface
protected:
    void init() Q_DECL_OVERRIDE;
    MultiplexSerialPortBridge* mp_bridge;
private:
    QString    m_configPath = QStringLiteral("./LowerPCSerailConfig.json");
    bool       m_autoStart = true;
};

#endif // MULTIPLEXSERIALPORTPLUGIN_H
