#ifndef QES_FRAMELESS_PLUGIN_H
#define QES_FRAMELESS_PLUGIN_H

#include <QESCore/Plugin.h>

#include "ShellListener.h"

namespace QES {
namespace frameless { class FramelessManager; }
}

/**
 * @brief 无边框界面监听器：Shell 就绪时注册 FramelessManager
 */
class FramelessUiListener : public QES::ui::ShellListener
{
public:
    explicit FramelessUiListener(QObject* plugin);

    void onShellReady(QES::ui::Shell& shell) override;
    void onShellClosing(QES::ui::Shell& shell) override;

private:
    QString ownerName() const;

    QObject* m_plugin;
};

/**
 * @brief 无边框界面插件
 *
 * 只继承 QES::Plugin，通过 ShellListener + UiManager 子类提供无边框能力；
 * 对 UiPlugin 零修改，卸载时 Shell::removeByOwner(owner) 一键回收。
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
