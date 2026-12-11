#ifndef QES_FRAMELESS_PLUGIN_H
#define QES_FRAMELESS_PLUGIN_H

#include "UiExtension.h"
#include "AppWindowListener.h"

/**
 * @brief 无边框界面监听器：AppWindow 就绪时注册 FramelessManager
 */
class FramelessUiListener : public QES::ui::AppWindowListener
{
public:
    void onWindowReady(QES::ui::AppWindow& shell) override;
    void onWindowClosing(QES::ui::AppWindow& shell) override;
};

/**
 * @brief 无边框界面插件
 *
 * 继承 QES::ui::UiExtension：装配流程（Listener 注册/注销、按 owner 回收）
 * 由基类模板完成，本类只负责创建 Listener。
 */
class FramelessPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "Frameless.json")

public:
    explicit FramelessPlugin(QObject* parent = nullptr) : UiExtension(parent) {}

protected:
    QES::ui::AppWindowListener* createListener() override
    {
        return new FramelessUiListener();
    }
};

#endif // QES_FRAMELESS_PLUGIN_H
