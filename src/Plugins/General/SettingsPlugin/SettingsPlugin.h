#ifndef SETTINGSPLUGIN_H
#define SETTINGSPLUGIN_H

#include <UiExtension.h>
#include <QVariantList>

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

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(QString dialogTitle READ dialogTitle WRITE setDialogTitle)
    Q_PROPERTY(QVariantList dialogSize READ dialogSize WRITE setDialogSize)
    Q_PROPERTY(bool generalPageEnabled READ generalPageEnabled WRITE setGeneralPageEnabled)
    Q_PROPERTY(bool paramsPageEnabled READ paramsPageEnabled WRITE setParamsPageEnabled)
    Q_PROPERTY(bool menuEntryEnabled READ menuEntryEnabled WRITE setMenuEntryEnabled)
    Q_PROPERTY(QString buttonToolTip READ buttonToolTip WRITE setButtonToolTip)

public:
    explicit SettingsPlugin(QObject* parent = nullptr);

    QString dialogTitle() const { return m_dialogTitle; }
    void setDialogTitle(const QString& v) { m_dialogTitle = v; }
    QVariantList dialogSize() const { return m_dialogSize; }
    void setDialogSize(const QVariantList& v) { m_dialogSize = v; }
    bool generalPageEnabled() const { return m_generalPageEnabled; }
    void setGeneralPageEnabled(const bool& v) { m_generalPageEnabled = v; }
    bool paramsPageEnabled() const { return m_paramsPageEnabled; }
    void setParamsPageEnabled(const bool& v) { m_paramsPageEnabled = v; }
    bool menuEntryEnabled() const { return m_menuEntryEnabled; }
    void setMenuEntryEnabled(const bool& v) { m_menuEntryEnabled = v; }
    QString buttonToolTip() const { return m_buttonToolTip; }
    void setButtonToolTip(const QString& v) { m_buttonToolTip = v; }

protected:
    QES::ui::AppWindowListener* createListener() Q_DECL_OVERRIDE;
private:
    QString    m_dialogTitle = QStringLiteral("设置");
    QVariantList m_dialogSize = QVariantList();
    bool       m_generalPageEnabled = false;
    bool       m_paramsPageEnabled = true;
    bool       m_menuEntryEnabled = false;
    QString    m_buttonToolTip = QStringLiteral("设置");
};

#endif // SETTINGSPLUGIN_H
