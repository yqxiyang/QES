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

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(QString defaultStyle READ defaultStyle WRITE setDefaultStyle)
    Q_PROPERTY(bool showNoneEntry READ showNoneEntry WRITE setShowNoneEntry)
    Q_PROPERTY(QString noneEntryText READ noneEntryText WRITE setNoneEntryText)
    Q_PROPERTY(QString buttonToolTip READ buttonToolTip WRITE setButtonToolTip)

public:
    explicit ThemePlugin(QObject* parent = nullptr);

    QString defaultStyle() const { return m_defaultStyle; }
    void setDefaultStyle(const QString& v) { m_defaultStyle = v; }
    bool showNoneEntry() const { return m_showNoneEntry; }
    void setShowNoneEntry(const bool& v) { m_showNoneEntry = v; }
    QString noneEntryText() const { return m_noneEntryText; }
    void setNoneEntryText(const QString& v) { m_noneEntryText = v; }
    QString buttonToolTip() const { return m_buttonToolTip; }
    void setButtonToolTip(const QString& v) { m_buttonToolTip = v; }

protected:
    QES::ui::AppWindowListener* createListener() Q_DECL_OVERRIDE;
private:
    QString    m_defaultStyle = QStringLiteral("light");
    bool       m_showNoneEntry = true;
    QString    m_noneEntryText = QStringLiteral("恢复默认样式");
    QString    m_buttonToolTip = QStringLiteral("切换皮肤");
};

#endif // THEMEPLUGIN_H
