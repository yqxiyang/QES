#ifndef UIPLUGIN_H
#define UIPLUGIN_H

#include "UiExtension.h"
class AppListener;

/**
 * @brief 主界面插件
 *
 * 本工程同时承担两个角色：
 *   1. 作为插件被宿主加载，负责创建并显示主界面（AppWindow）；
 *   2. 作为"基础 UI 框架"，向后续界面插件导出 AppWindow、UiManager 抽象、
 *      各区域 Manager（Action/Menu/ToolBar/Central/Dock/StatusBar/Window）
 *      与 AppWindowListener / CentralListener。
 *
 * 宿主插件本身不往界面里挂业务，只负责把 AppWindow 立起来。
 * 新增界面功能（托盘、无边框等）通过外部插件的 UiManager 子类接入，
 * 不需要修改本工程。
 */
class UiFrameworkPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "UiFramework.json")

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(QString title READ title WRITE setTitle)
    Q_PROPERTY(QString showMode READ showMode WRITE setShowMode)
    Q_PROPERTY(QString statusMessage READ statusMessage WRITE setStatusMessage)
    Q_PROPERTY(int statusTimeoutMs READ statusTimeoutMs WRITE setStatusTimeoutMs)
    Q_PROPERTY(bool trayEnabled READ trayEnabled WRITE setTrayEnabled)
    Q_PROPERTY(QString trayIcon READ trayIcon WRITE setTrayIcon)




public:
    explicit UiFrameworkPlugin(QObject *parent = nullptr);

    QString title() const { return m_title; }
    void setTitle(const QString& v) { m_title = v; }
    QString showMode() const;
    void setShowMode(const QString& v);
    QString statusMessage() const { return m_statusMessage; }
    void setStatusMessage(const QString& v) { m_statusMessage = v; }
    int statusTimeoutMs() const { return m_statusTimeoutMs; }
    void setStatusTimeoutMs(const int& v) { m_statusTimeoutMs = v; }
    bool trayEnabled() const { return m_trayEnabled; }
    void setTrayEnabled(const bool& v) { m_trayEnabled = v; }



    QString trayIcon() const {return m_trayIcon;}
    void setTrayIcon(const QString &trayIcon){m_trayIcon = trayIcon;}

protected:



    // UiExtension interface
protected:
    QES::ui::AppWindowListener *createListener() Q_DECL_OVERRIDE;
    void plugindLoaded() Q_DECL_OVERRIDE;
private:
    QString    m_title = QStringLiteral("QES");
    QString    m_showMode = QStringLiteral("auto");
    QString    m_statusMessage = QStringLiteral("就绪");
    int        m_statusTimeoutMs = 0;
    bool       m_trayEnabled = false;
    QString      m_trayIcon;
    class AppListener* listener = nullptr;
};

#endif // UIPLUGIN_H
