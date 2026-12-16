#ifndef THEMEPLUGIN_H
#define THEMEPLUGIN_H

#include <UiExtension.h>

/**
 * @brief 换肤插件
 *
 * 在标题栏工具区放一个下拉按钮，列出 <bin>/style/qss 下的皮肤，
 * 选择后通过 qssSwitch 事件完成切换；目录变化自动刷新列表。
 */
class ThemePlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "ThemePlugin.json")

public:
    explicit ThemePlugin(QObject* parent = nullptr);

protected:
    QES::ui::AppWindowListener* createListener() Q_DECL_OVERRIDE;
};

#endif // THEMEPLUGIN_H
