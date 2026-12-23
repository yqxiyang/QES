#ifndef NETWORKSETTINGSPAGE_H
#define NETWORKSETTINGSPAGE_H

#include <QObject>
#include <QString>

#include <ViewFactory.h>

class HighPerformanceNetworkPlugin;

/**
 * @file    NetworkSettingsPage.h
 * @brief   高性能网络插件的"网络"设置页
 *
 * 由两部分组成：
 *   - NetworkSettingsPageFactory：设置页内容工厂，每次打开设置对话框时
 *     重新构建页面，左侧列出已创建的 UDP/TCP 传输，右侧复用
 *     HighPerformanceNetwork 库的 INetworkConfigWidget 展示/编辑配置，
 *     并提供"应用配置"按钮以新配置重启所选传输。
 *   - NetworkSettingsController：显隐控制器，监听 NetworkManager 的
 *     transportCreated/transportDestroyed，仅当存在至少一个 UDP/TCP 传输
 *     时才向 SettingsRegistry 注册该页，全部销毁后移除——保证"只有创建
 *     过的网络项目（UDP/TCP）才会在设置中显示"。
 */

/**
 * @brief 网络传输设置页内容工厂
 */
class NetworkSettingsPageFactory : public QES::ui::ViewFactory
{
public:
    explicit NetworkSettingsPageFactory(HighPerformanceNetworkPlugin* plugin = nullptr);

    QWidget* create(QWidget* parent) Q_DECL_OVERRIDE;
    QString className() const Q_DECL_OVERRIDE;

private:
    HighPerformanceNetworkPlugin* m_plugin;
};

/**
 * @brief 网络设置页显隐控制器
 */
class NetworkSettingsController : public QObject
{
    Q_OBJECT
public:
    explicit NetworkSettingsController(const QString& owner, QObject* parent = nullptr);
    ~NetworkSettingsController() Q_DECL_OVERRIDE;


    /// 是否属于设置页关心的网络类型（UDP / TCP 服务端 / TCP 客户端）
    static bool isNetType(const QString& type);

private Q_SLOTS:
    void refresh();

private:
    QString                    m_owner;
    QString                    m_pageTitle;
    NetworkSettingsPageFactory m_factory;
};

#endif // NETWORKSETTINGSPAGE_H
