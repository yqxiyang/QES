#ifndef UIPLUGIN_H
#define UIPLUGIN_H

#include "UiExtension.h"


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





public:
    explicit UiFrameworkPlugin(QObject *parent = nullptr);

protected:



    // UiExtension interface
protected:
    QES::ui::AppWindowListener *createListener() Q_DECL_OVERRIDE;
    void plugindLoaded() Q_DECL_OVERRIDE;
};

#endif // UIPLUGIN_H
