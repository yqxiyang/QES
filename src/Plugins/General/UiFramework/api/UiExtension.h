#ifndef QES_UI_EXTENSION_H
#define QES_UI_EXTENSION_H

#include "UiFramework_global.h"
#include "Module.h"
#include "MethodRegistry.h"
#include <QESCore/Plugin.h>

namespace QES {
namespace ui {

class AppWindowListener;

/**
 * @brief 界面插件基类：将"窗口装配 / 按 owner 回收"模板化
 *
 * 派生插件只需实现唯一扩展点 createListener()，具体的界面装配
 * （菜单/工具条/面板/托盘/自定义 UiManager 等）全部在自己的
 * AppWindowListener 子类中实现；init()/closed() 为 final，
 * 派生类不再接触装配流程。
 *
 * 框架负责：
 *   - init()：创建 Listener、注入 ownerName（= 插件 json name）、注册到 AppWindow；
 *   - closed()：注销并销毁 Listener，removeByOwner 一键回收该插件全部界面资源。
 *
 * @note 界面插件 json 必须声明 depends:["UiFramework"]，
 *       pro 必须 DEPENDS = UiFramework；依赖机制保证本类 init() 执行时
 *       主窗口已创建，addListener 会立即回调 onWindowReady()。
 */
class UIFRAME_EXPORT UiExtension : public QES::Plugin,public QES::Module
{
    Q_OBJECT
    QES_CLASS(UiExtension)

    ON(PluginsLoaded,plugindLoaded)

public:
    /**
     * @brief 构造界面插件基类
     * @param parent QObject 父对象
     */
    explicit UiExtension(QObject* parent = nullptr);

    /**
     * @brief 析构界面插件基类
     *
     * Listener 的注销与销毁已在 closed() 完成，这里只做兜底释放。
     */
    ~UiExtension() Q_DECL_OVERRIDE;

protected:
    /**
     * @brief 创建 Listener、注入 ownerName 并注册到 AppWindow
     * @note QES::Plugin 模板实现（final，禁止覆盖）
     */
    void init() Q_DECL_FINAL;

    /**
     * @brief 注销并销毁 Listener，回收该插件全部界面资源
     * @return 恒为 true
     * @note QES::Plugin 模板实现（final，禁止覆盖）
     */
    bool closed() Q_DECL_FINAL;

    /**
     * @brief 唯一扩展点：创建窗口监听器
     * @return 新建的监听器指针；由本基类接管（注册/注销/销毁）
     *
     * 装配内容在 Listener 的 onWindowReady()/onWindowClosing()/
     * onWindowCloseRequested() 中实现。
     */
    virtual AppWindowListener* createListener() = 0;

    /**
     * @brief 全部插件加载完成（PluginsLoaded）后的回调
     *
     * 默认空实现；派生类可在此做依赖其他插件 UI 的收尾工作。
     */
    virtual void plugindLoaded(){}
private:
    AppWindowListener* m_listener;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_EXTENSION_H
