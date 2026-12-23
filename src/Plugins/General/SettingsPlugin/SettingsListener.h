#ifndef SETTINGSLISTENER_H
#define SETTINGSLISTENER_H

#include <QObject>

#include <AppWindowListener.h>
#include "SettingsPage.h"
#include "PluginParamsPage.h"

class QToolButton;

namespace QES { namespace ui { class AppWindow; } }

/**
 * @brief 内置"通用"设置页
 *
 * 显示运行目录、程序目录与 Qt 版本，同时作为注册表用法示例：
 * 它和外部插件一样通过 SettingsRegistry::addPage() 挂进设置窗口。
 */
class GeneralPageFactory : public QES::ui::ViewFactory
{
public:
    QWidget* create(QWidget* parent) Q_DECL_OVERRIDE;
    QString className() const Q_DECL_OVERRIDE;
};

/**
 * @brief 设置插件的界面装配
 *
 * 在无边框标题栏右侧区（换肤按钮旁）放一个按钮，
 * 点击弹出以 QTabWidget 组织的设置对话框，页签内容来自
 * QES::ui::SettingsRegistry：任何插件注册一页即可出现在这里。
 */
class SettingsListener : public QObject,
                         public QES::ui::AppWindowListener
{
    Q_OBJECT

public:
    explicit SettingsListener(QObject* parent = nullptr);
    ~SettingsListener() Q_DECL_OVERRIDE;

    void onWindowReady(QES::ui::AppWindow& shell) Q_DECL_OVERRIDE;
    /// 菜单动作回调也要能打开对话框
    void openSettings();

private:

    void open(void *ctx);

    QToolButton*           m_button;
    GeneralPageFactory     m_generalPage;
};

#endif // SETTINGSLISTENER_H
