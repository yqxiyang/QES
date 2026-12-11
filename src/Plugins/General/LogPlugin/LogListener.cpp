#include "LogListener.h"
#include <AppWindow.h>
#include <DockManager.h>
#include <ViewFactory.h>
#include <TinyLog/TinyLog.h>
class  LogView : public QES::ui::ViewFactory
{


    // ViewFactory interface
public:
    QWidget *create(QWidget *parent) Q_DECL_OVERRIDE;
    QString className() const Q_DECL_OVERRIDE;
};


LogListener::LogListener()
{

}

void LogListener::onWindowReady(QES::ui::AppWindow &shell)
{
    shell.docks()->addDock("Log","日志",new LogView,10,QES::ui::DockBottom,"LOG");
}

QWidget *LogView::create(QWidget *parent)
{
    return TL::createLogWidget(parent,TL::DefaultCategory);

}

QString LogView::className() const
{
    return QStringLiteral("LogView");
}
