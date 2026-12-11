#ifndef DEMOTEST_H
#define DEMOTEST_H

#include <UiExtension.h>


#include <AppWindowListener.h>

class DemoTest : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "DemoTest.json")

public:
    explicit DemoTest(QObject *parent = nullptr);


    // UiExtension interface
protected:
    QES::ui::AppWindowListener *createListener() Q_DECL_OVERRIDE;
};

#endif // DEMOTEST_H
