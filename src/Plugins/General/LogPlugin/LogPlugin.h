#ifndef LOGPLUGIN_H
#define LOGPLUGIN_H

#include "UiExtension.h"

class LogPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "LogPlugin.json")

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(QString dockId READ dockId WRITE setDockId)
    Q_PROPERTY(QString dockTitle READ dockTitle WRITE setDockTitle)
    Q_PROPERTY(QString dockArea READ dockArea WRITE setDockArea)
    Q_PROPERTY(int dockOrder READ dockOrder WRITE setDockOrder)

public:
    explicit LogPlugin(QObject *parent = nullptr);

    QString dockId() const { return m_dockId; }
    void setDockId(const QString& v) { m_dockId = v; }
    QString dockTitle() const { return m_dockTitle; }
    void setDockTitle(const QString& v) { m_dockTitle = v; }
    QString dockArea() const { return m_dockArea; }
    void setDockArea(const QString& v) { m_dockArea = v; }
    int dockOrder() const { return m_dockOrder; }
    void setDockOrder(const int& v) { m_dockOrder = v; }


    // UiExtension interface
protected:
    QES::ui::AppWindowListener *createListener() Q_DECL_OVERRIDE;
private:
    QString    m_dockId = QStringLiteral("Log");
    QString    m_dockTitle = QStringLiteral("日志");
    QString    m_dockArea = QStringLiteral("Bottom");
    int        m_dockOrder = 10;
};

#endif // LOGPLUGIN_H
