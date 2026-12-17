#ifndef SETTINGSPLUGIN_H
#define SETTINGSPLUGIN_H

#include <UiExtension.h>

/**
 * @brief 设置插件
 *
 * 标题栏右侧放一个设置按钮，弹出 QTabWidget 组织的设置对话框；
 * 各插件通过 UiFramework 的 SettingsRegistry 注册自己的设置页。
 */
class SettingsPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "SettingsPlugin.json")

public:
    explicit SettingsPlugin(QObject* parent = nullptr);

protected:
    QES::ui::AppWindowListener* createListener() Q_DECL_OVERRIDE;
};

#endif // SETTINGSPLUGIN_H
