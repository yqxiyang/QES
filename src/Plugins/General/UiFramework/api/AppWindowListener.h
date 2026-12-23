#ifndef QES_UI_APPWINDOWLISTENER_H
#define QES_UI_APPWINDOWLISTENER_H

#include "UiFramework_global.h"

#include <QObject>
#include <QString>
#include <QVariant>

namespace QES {
namespace ui {

class AppWindow;

/**
 * @brief 主界面监听器
 *
 * 插件不需要继承任何"UI 插件基类"，只要实现本接口并注册到 AppWindow，
 * 就能在 onWindowReady() 里通过各区域 manager（MenuManager / ToolBarManager /
 * CentralManager / DockManager / StatusBarManager / WindowManager /
 * TrayManager）往主界面挂内容；也可以用 AppWindow::addManager() 注册自己
 * 的 UiManager 子类（托盘、无边框等），无需修改 UiFrameworkPlugin。
 *
 * 用法（插件自己的 init() 里）：
 *   QES::ui::AppWindow::instance()->addListener(myListener);
 *
 * @note 注册时如果 AppWindow 已经就绪，会立即回调 onWindowReady()，
 *       所以插件加载顺序不影响结果。
 *       插件卸载时调用 AppWindow::removeByOwner(owner) 即可一键回收资源。
 */
class UIFRAME_EXPORT AppWindowListener
{
public:
    /**
     * @brief 析构监听器
     *
     * AppWindow 不持有监听器所有权，析构前应先调用 removeListener()。
     */
    virtual ~AppWindowListener();

    /**
     * @brief 主界面可用时的回调
     * @param shell 主界面引用
     *
     * 在这里用 shell 的 manager 注册菜单/工具条/面板/托盘等内容。
     * 注册到已就绪的 AppWindow 时会立即回调，因此无需关心加载顺序。
     */
    virtual void onWindowReady(AppWindow& shell) = 0;

    /**
     * @brief 主界面销毁前的回调
     * @param shell 主界面引用
     *
     * 用于清理自己持有的界面资源（默认不做）。
     */
    virtual void onWindowClosing(AppWindow& shell);

    /**
     * @brief 用户请求关闭主窗口（点 X / Alt+F4）时询问：true 允许，false 否决
     * @param shell 主界面引用
     * @return true 允许关闭；false 否决本次关闭
     *
     * 通用扩展点，默认允许。典型用法：
     *   - "关闭到托盘"：返回 false，并 window.hide() + 托盘气泡提示；
     *   - "关闭前确认"：返回 false 弹确认框，用户确认后再调 window.close()。
     *
     * @note 插件卸载/进程退出走 AppWindow 析构路径，不经过本回调。
     *       任一监听器否决则本次关闭被取消；遍历使用快照，允许回调中注销自身。
     */
    virtual bool onWindowCloseRequested(AppWindow& shell);

    /**
     * @brief 注入插件对象（由 UiExtension 在注册 Listener 前调用）
     *
     * 插件启动参数由框架经 metaObject() 注入到插件对象的 Q_PROPERTY 上，
     * Listener 持插件对象即可在 onWindowReady() 里用 param<T>() 读取，
     * 无需把参数逐个转发，也无需修改 UiFrameworkPlugin。
     */
    void setPlugin(QObject* plugin);

    /// 获取所属插件对象；未注入时返回 nullptr
    QObject* plugin() const;

    /**
     * @brief 读取本插件的启动参数
     * @param name     Q_PROPERTY 属性名（与 plugins.<name> 下的配置键一致）
     * @param fallback 属性不存在或无效时的默认值
     */
    template <typename T>
    T param(const char* name, const T& fallback = T()) const
    {
        const QVariant v = m_plugin ? m_plugin->property(name) : QVariant();
        return v.isValid() ? qvariant_cast<T>(v) : fallback;
    }

    /**
     * @brief setParam  设置本插件的配置参数
     * @param name      Q_PROPERTY 属性名（与 plugins.<name> 下的配置键一致）
     * @param param     属性值
     * @return          设置成功返回 true 否则 false
     */
    template <typename T>
    bool setParam(const char* name ,T param)
    {
        return m_plugin->setProperty(name,QVariant::fromValue<T>(param));
    }

    /**
     * @brief 设置资源归属名
     * @param owner 归属名（插件 json name），为空表示不随插件卸载回收
     */
    void setOwnerName(const QString& owner);

    /**
     * @brief 获取资源归属名
     * @return 由 UiExtension 注册时注入的插件 json name；未设置时为空
     */
    QString ownerName() const;

private:
    QString   m_ownerName;
    QObject*  m_plugin = nullptr;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_APPWINDOWLISTENER_H
