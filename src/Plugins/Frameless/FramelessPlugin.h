#ifndef QES_FRAMELESS_PLUGIN_H
#define QES_FRAMELESS_PLUGIN_H

#include <QESCore/Plugin.h>

#include "AppWindowListener.h"

namespace QES {
namespace frameless { class FramelessManager; }
}

/**
 * @brief 无边框界面监听器：AppWindow 就绪时注册 FramelessManager
 */
class FramelessUiListener : public QES::ui::AppWindowListener
{
public:
    explicit FramelessUiListener(QObject* plugin);

    void onWindowReady(QES::ui::AppWindow& shell) override;
    void onWindowClosing(QES::ui::AppWindow& shell) override;

private:
    QString ownerName() const;

    QObject* m_plugin;
};

/**
 * @brief 无边框界面插件
 *
 * 只继承 QES::Plugin，通过 AppWindowListener + UiManager 子类提供无边框能力；
 * 对 UiFrameworkPlugin 零修改，卸载时 AppWindow::removeByOwner(owner) 一键回收。
 */
class FramelessPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "Frameless.json")

public:
    explicit FramelessPlugin(QObject* parent = nullptr);
    ~FramelessPlugin();

protected:
    void init() override;
    bool closed() override;

private:
    FramelessUiListener* m_listener;
};

#endif // QES_FRAMELESS_PLUGIN_H
