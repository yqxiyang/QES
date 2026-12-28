#ifndef PERSONALCENTERPLUGIN_H
#define PERSONALCENTERPLUGIN_H

#include <UiExtension.h>

/**
 * @brief 个人中心插件（General 基础能力插件）
 *
 * 继承 QES::ui::UiExtension：由基类统一完成 AppWindowListener 的创建、
 * ownerName 注入、注册与按 owner 回收；本插件只实现 createListener()，
 * 界面装配在 PersonalCenterListener::onWindowReady() 中执行。
 *
 * 通过 TitleBar::addToolWidget(ToolWidgetDesc) 把「个人中心」按钮挂在工具目录首位，
 * 使用 PermissionCore 的固定接口查看与修改当前登录用户的信息。
 *
 * 权限点 personal.center 挂在以插件名 PersonalCenterPlugin 为 key 的分组下，
 * 可在角色权限树中整组勾选或单独授权。
 */
class PersonalCenterPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "PersonalCenterPlugin.json")

public:
    explicit PersonalCenterPlugin(QObject* parent = nullptr);

protected:
    QES::ui::AppWindowListener* createListener() Q_DECL_OVERRIDE;
};

#endif // PERSONALCENTERPLUGIN_H
