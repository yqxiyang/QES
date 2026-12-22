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

    // 插件启动参数：由框架经 metaObject() 注入/回写，见 plugins.<name>
    Q_PROPERTY(int titleBarHeight READ titleBarHeight WRITE setTitleBarHeight)
    Q_PROPERTY(QString title READ title WRITE setTitle)
    Q_PROPERTY(int resizeBorder READ resizeBorder WRITE setResizeBorder)

public:
    explicit FramelessPlugin(QObject* parent = nullptr) : UiExtension(parent) {}

    int titleBarHeight() const { return m_titleBarHeight; }
    void setTitleBarHeight(const int& v) { m_titleBarHeight = v; }
    QString title() const { return m_title; }
    void setTitle(const QString& v) { m_title = v; }
    int resizeBorder() const { return m_resizeBorder; }
    void setResizeBorder(const int& v) { m_resizeBorder = v; }

protected:
    QES::ui::AppWindowListener* createListener() override
    {
        return new FramelessUiListener();
    }
private:
    bool       m_enabled = true;
    int        m_titleBarHeight = 32;
    QString    m_title = QString();
    int        m_resizeBorder = 6;
};

#endif // QES_FRAMELESS_PLUGIN_H
