#ifndef QES_PERMISSION_PLUGIN_H
#define QES_PERMISSION_PLUGIN_H

#include <UiExtension.h>
#include <QString>

/**
 * @brief 权限管理插件入口（General 基础能力插件）
 *
 * 核心（类型/注册表/存储/Manager/Guard）在 Libs/PermissionCore 中固定加载，
 * 且由 Application 在启动阶段固定初始化（不受本插件 enable 配置影响，避免
 * 通过 QESRuntime.json 关闭插件绕过登录）。本插件继承 QES::ui::UiExtension，
 * 只负责交互逻辑：由基类注入 ownerName 并注册 PermissionClient
 * （AppWindowListener），在 onWindowReady() 中组装登录窗、首屏门禁与
 * 用户/角色/权限点管理界面及权限加载开关页；closed() 逆序回收界面。
 *
 * 数据库由程序唯一的全局配置决定（QESRuntime.json 顶层 database 节点，启动时
 * 由 Application 调用 Storage::Orm::configure 一次），权限插件不持有、也不修改
 * 数据库连接信息。
 *
 * 启动参数由框架经 metaObject() 注入/回写，见 QESRuntime.json 的
 * plugins.PermissionPlugin。
 */
class PermissionPlugin : public QES::ui::UiExtension
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "PermissionPlugin.json")

    Q_PROPERTY(bool seedOnStart      READ seedOnStart      WRITE setSeedOnStart)
    Q_PROPERTY(bool showLoginOnStart READ showLoginOnStart WRITE setShowLoginOnStart)
    Q_PROPERTY(bool gateMainWindow   READ gateMainWindow   WRITE setGateMainWindow)

public:
    explicit PermissionPlugin(QObject* parent = nullptr);

    bool seedOnStart() const { return m_seedOnStart; }
    void setSeedOnStart(const bool& v) { m_seedOnStart = v; }
    bool showLoginOnStart() const { return m_showLoginOnStart; }
    void setShowLoginOnStart(const bool& v) { m_showLoginOnStart = v; }
    bool gateMainWindow() const { return m_gateMainWindow; }
    void setGateMainWindow(const bool& v) { m_gateMainWindow = v; }

protected:
    QES::ui::AppWindowListener* createListener() Q_DECL_OVERRIDE;

private:
    bool m_seedOnStart      = true;
    bool m_showLoginOnStart = true;
    bool m_gateMainWindow   = true;
};

#endif // QES_PERMISSION_PLUGIN_H
