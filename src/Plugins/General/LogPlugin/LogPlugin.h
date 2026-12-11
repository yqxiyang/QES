#ifndef LOGPLUGIN_H
#define LOGPLUGIN_H

#include "UiExtension.h"

class LogPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "LogPlugin.json")

public:
    explicit LogPlugin(QObject *parent = nullptr);


    // UiExtension interface
protected:
    QES::ui::AppWindowListener *createListener() Q_DECL_OVERRIDE;
};

#endif // LOGPLUGIN_H
