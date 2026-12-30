#ifndef QES_FRAMELESS_PLUGIN_H
#define QES_FRAMELESS_PLUGIN_H

#include "UiExtension.h"
#include "AppWindowListener.h"
#include <QESCore/GuiModule.h>
/**
 * @brief 无边框界面监听器：AppWindow 就绪时注册 FramelessManager
 */
class FramelessUiListener : public QES::ui::AppWindowListener ,public QES::Module
{
    QES_CLASS(FramelessUiListener)
    PB(showMode ,void *)
public:
    ~FramelessUiListener() override;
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
    Q_PROPERTY(int resizeBorder READ resizeBorder WRITE setResizeBorder)

    // 通用无边框窗口（FramelessWidget/Dialog/MessageBox）的默认外观
    Q_PROPERTY(int defaultTitleBarHeight READ defaultTitleBarHeight WRITE setDefaultTitleBarHeight)
    Q_PROPERTY(int defaultResizeBorder READ defaultResizeBorder WRITE setDefaultResizeBorder)
    Q_PROPERTY(bool defaultResizable READ defaultResizable WRITE setDefaultResizable)

public:
    explicit FramelessPlugin(QObject* parent = nullptr) : UiExtension(parent) {}

    int titleBarHeight() const { return m_titleBarHeight; }
    void setTitleBarHeight(const int& v) { m_titleBarHeight = v; }
    QString title() const { return m_title; }
    void setTitle(const QString& v) { m_title = v; }
    int resizeBorder() const { return m_resizeBorder; }
    void setResizeBorder(const int& v) { m_resizeBorder = v; }

    int defaultTitleBarHeight() const { return m_defaultTitleBarHeight; }
    void setDefaultTitleBarHeight(const int& v) { m_defaultTitleBarHeight = v; }
    int defaultResizeBorder() const { return m_defaultResizeBorder; }
    void setDefaultResizeBorder(const int& v) { m_defaultResizeBorder = v; }
    bool defaultResizable() const { return m_defaultResizable; }
    void setDefaultResizable(const bool& v) { m_defaultResizable = v; }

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
    int        m_defaultTitleBarHeight = 32;
    int        m_defaultResizeBorder = 6;
    bool       m_defaultResizable = true;
};

#endif // QES_FRAMELESS_PLUGIN_H
