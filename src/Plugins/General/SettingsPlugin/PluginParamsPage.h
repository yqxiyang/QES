#ifndef QES_PLUGIN_PARAMS_PAGE_H
#define QES_PLUGIN_PARAMS_PAGE_H

#include "SettingsPage.h"

/**
 * @brief "插件参数"设置页工厂
 *
 * 经 UiFramework 的 SettingsRegistry / ViewFactory API 注册，不修改
 * UiFrameworkPlugin。页面读取 QESRuntime.json 的 plugins.<name> 节点，
 * 按值类型生成编辑控件；保存后写回配置文件，由框架在下一次启动时
 * 经 metaObject() 注入到插件对象。
 *
 * 这是"插件参数 + UiFramework API"两条拓展路径的汇合点：
 * 参数是数据，设置页是界面，二者都不需要改框架核心。
 */
class PluginParamsPageFactory : public QES::ui::ViewFactory
{
public:
    QWidget* create(QWidget* parent) Q_DECL_OVERRIDE;
    QString className() const Q_DECL_OVERRIDE;
};

#endif // QES_PLUGIN_PARAMS_PAGE_H
