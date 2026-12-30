#ifndef DEMOTEST_H
#define DEMOTEST_H

#include <UiExtension.h>

#include <QByteArray>
#include <AppWindowListener.h>
#include <HighPerformanceNetwork/NetworkManager.h>
class DemoTest : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "DemoTest.json")
    QES_CLASS(DemoTest)
    PB(netCreate,  QString, QString)
    PB(netStart,  QString, HPN::TransportConfig)

    ON(netDataReceived,onRect)

public:
    explicit DemoTest(QObject *parent = nullptr);

    void onRect(QString t, QByteArray d , QString ip , quint16 p);

    // UiExtension interface
protected:
    QES::ui::AppWindowListener *createListener() Q_DECL_OVERRIDE;
};

#endif // DEMOTEST_H
