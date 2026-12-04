#ifndef UIPLUGIN_H
#define UIPLUGIN_H

#include "QESCore/Plugin.h"

class UiPlugin : public QES::PluginBase
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "UiPlugin.json")

public:
    explicit UiPlugin(QObject *parent = nullptr);



    // PluginBase interface
protected:
    void init() Q_DECL_OVERRIDE;
};

#endif // UIPLUGIN_H
