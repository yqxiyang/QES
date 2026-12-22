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
    const QString area = param<QString>("dockArea", QStringLiteral("Bottom"));
    QES::ui::DockArea dockArea = QES::ui::DockBottom;
    if (area == QStringLiteral("Left")) {
        dockArea = QES::ui::DockLeft;
    } else if (area == QStringLiteral("Right")) {
        dockArea = QES::ui::DockRight;
    } else if (area == QStringLiteral("Top")) {
        dockArea = QES::ui::DockTop;
    }

    shell.docks()->addDock(param<QString>("dockId", QStringLiteral("Log")),
                          param<QString>("dockTitle", QStringLiteral("日志")),
                          new LogView,
                          param<int>("dockOrder", 10),
                          dockArea,
                          ownerName());
}

QWidget *LogView::create(QWidget *parent)
{
    return TL::createLogWidget(parent,TL::DefaultCategory);

}

QString LogView::className() const
{
    return QStringLiteral("LogView");
}
