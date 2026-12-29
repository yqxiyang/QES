#include "DemoTest.h"
#include <QDebug>
#include <AppWindow.h>
class  DemoTestListener : public QES::ui::AppWindowListener
{


    // AppWindowListener interface
public:
    void onWindowReady(QES::ui::AppWindow &shell) Q_DECL_OVERRIDE;
};


DemoTest::DemoTest(QObject *parent)
    : QES::ui::UiExtension(parent)
{

}

void DemoTest::onRect(QString t, QByteArray d, QString ip, quint16 p)
{
    qDebug()<<t<<d.toHex(' ')<<ip<<p;
}

QES::ui::AppWindowListener *DemoTest::createListener()
{
    qDebug()<<Q_FUNC_INFO;

    post_netCreate(HPN::UDP,"UDP1");
    post_netCreate(HPN::UDP,"UDP2");

    HPN::TransportConfig c1;
    c1.localPort = 1001;
    c1.localAddress = QStringLiteral("127.0.0.1");

    HPN::TransportConfig c2 ;
    c2.localPort = 1002;
    c2.localAddress = QStringLiteral("127.0.0.1");

    post_netStart("UDP1",c1);
    post_netStart("UDP2",c2);

    return new DemoTestListener();
}

void DemoTestListener::onWindowReady(QES::ui::AppWindow &shell)
{




    qDebug()<<shell.windowTitle();
}
