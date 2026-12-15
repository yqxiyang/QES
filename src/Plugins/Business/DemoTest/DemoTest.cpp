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

QES::ui::AppWindowListener *DemoTest::createListener()
{
    qDebug()<<Q_FUNC_INFO;
    return new DemoTestListener();
}

void DemoTestListener::onWindowReady(QES::ui::AppWindow &shell)
{
    qDebug()<<shell.windowTitle();
}
