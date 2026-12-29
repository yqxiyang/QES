#include "LogListener.h"
#include "LogCategoryRegistry.h"
#include <AppWindow.h>
#include <DockManager.h>
#include <ViewFactory.h>
#include <TinyLog/TinyLog.h>
#include <QTabWidget>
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
    QWidget* defaultLog = TL::createLogWidget(parent, TL::DefaultCategory);

    // 其它插件注册的日志分类页：有注册才做页签，否则保持原单页视图
    const QList<QES::log::LogCategoryDesc> extra =
            QES::log::LogCategoryRegistry::instance()->categories();
    if (extra.isEmpty()) {
        return defaultLog;
    }

    QTabWidget* tabs = new QTabWidget(parent);
    tabs->setObjectName(QStringLiteral("QESLogCategoryTabs"));
    defaultLog->setParent(tabs);
    tabs->addTab(defaultLog, QStringLiteral("日志"));
    for (int i = 0; i < extra.size(); ++i) {
        const QES::log::LogCategoryDesc& desc = extra.at(i);
        QWidget* page = desc.factory ? desc.factory(tabs) : nullptr;
        if (!page) {
            continue;
        }
        tabs->addTab(page, desc.title.isEmpty() ? desc.id : desc.title);
    }
    return tabs;
}

QString LogView::className() const
{
    return QStringLiteral("LogView");
}
