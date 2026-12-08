#ifndef QES_DEMO_UIPLUGIN_H
#define QES_DEMO_UIPLUGIN_H

#include <QESCore/Plugin.h>

#include "AppWindowListener.h"
#include "ViewFactory.h"

class QWidget;

/// 停靠面板工厂：框架只通过它要一个 QWidget*
struct DemoDockFactory : QES::ui::ViewFactory
{
    QWidget* create(QWidget* parent) override;
    QString  className() const override;
};

/// 中央页签工厂
struct DemoPageFactory : QES::ui::ViewFactory
{
    QWidget* create(QWidget* parent) override;
    QString  className() const override;
};

/**
 * @brief 界面监听器：在不继承任何 UI 基类的前提下扩展主界面
 */
class DemoUiListener : public QES::ui::AppWindowListener
{
public:
    explicit DemoUiListener(QObject* plugin);
    ~DemoUiListener();

    void onWindowReady(QES::ui::AppWindow& shell) override;
    void onWindowClosing(QES::ui::AppWindow& shell) override;

    /// 供"打开示例页"动作使用：页签工厂在监听器生命周期内有效
    QES::ui::ViewFactory* pageFactory();

    /// 资源归属名：注册与清理必须使用完全相同的 owner
    QString ownerName() const;

private:
    QObject*         m_plugin;
    DemoDockFactory  m_dockFactory;
    DemoPageFactory  m_pageFactory;
};

/**
 * @brief 界面插件示例
 *
 * 插件本身只继承现有的 QES::Plugin；
 * 界面内容通过 AppWindowListener + 各区域 Manager 补充，
 * 不需要任何"UI 插件基类"；卸载时 AppWindow::removeByOwner(owner) 一键回收。
 */
class UiDemoPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "UiDemo.json")

public:
    explicit UiDemoPlugin(QObject* parent = nullptr);
    ~UiDemoPlugin();

    /// 供动作回调使用
    void sayHello();

protected:
    void init() override;
    bool closed() override;

private:
    DemoUiListener* m_listener;
};

#endif // QES_DEMO_UIPLUGIN_H
