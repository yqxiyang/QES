#ifndef MULTIPLEXSERIALPORTPLUGIN_H
#define MULTIPLEXSERIALPORTPLUGIN_H
#include <QESCore/Plugin.h>
class MultiplexSerialPortBridge;
class MultiplexSerialPortPlugin :  public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "MultiplexSerialPortPlugin.json")
public:
    MultiplexSerialPortPlugin();

    // Plugin interface
protected:
    void init() Q_DECL_OVERRIDE;
    MultiplexSerialPortBridge* mp_bridge;
};

#endif // MULTIPLEXSERIALPORTPLUGIN_H
