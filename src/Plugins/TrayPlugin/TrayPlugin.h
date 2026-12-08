#ifndef QES_TRAY_PLUGIN_H
#define QES_TRAY_PLUGIN_H

#include <QESCore/Plugin.h>

#include "AppWindowListener.h"

namespace QES {
namespace tray { class TrayManager; }
}

/**
 * @brief 托盘监听器：主窗口就绪时注册 TrayManager 并装配默认托盘
 */
class TrayUiListener : public QES::ui::AppWindowListener
{
public:
    explicit TrayUiListener(QObject* plugin);

    void onWindowReady(QES::ui::AppWindow& window) override;
    void onWindowClosing(QES::ui::AppWindow& window) override;

private:
    QString ownerName() const;

    QObject* m_plugin;
};

/**
 * @brief 系统托盘基础扩展插件
 *
 * 默认提供：托盘图标（主窗口图标）、双击切换主窗口显隐、
 * 右键菜单[显示主窗口 | 退出]；气泡通知与其他菜单项由应用或
 * 后续插件通过 TrayManager 补充。
 */
class TrayPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "TrayPlugin.json")

public:
    explicit TrayPlugin(QObject* parent = nullptr);
    ~TrayPlugin();

protected:
    void init() override;
    bool closed() override;

private:
    TrayUiListener* m_listener;
};

#endif // QES_TRAY_PLUGIN_H
