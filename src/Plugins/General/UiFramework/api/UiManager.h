#ifndef QES_UI_UIMANAGER_H
#define QES_UI_UIMANAGER_H

#include "UiFramework_global.h"

#include <QString>

class QAction;

namespace QES {
namespace ui {

/**
 * @brief 界面管理器抽象基类（框架的稳定扩展点）
 *
 * AppWindow 只认识本接口，不认识任何具体区域：
 *   - 内置区域（菜单/工具条/中央区/Dock/状态栏/窗口/托盘）同样由
 *     ManagerFactoryRegistry 描述并装配；
 *   - 外部扩展（无边框等）由各自插件实现子类，经
 *     ManagerFactoryRegistry::registerFactory() 描述注册，框架按 order
 *     创建并挂载，新增功能不需要修改 UiFrameworkPlugin 任何代码（开闭原则）。
 *
 * 生命周期：所有权归 AppWindow，逆注册顺序 shutdown + delete。
 * 插件卸载时 AppWindow::removeByOwner(owner) 会先让所有 manager 清理该 owner
 * 的资源，再销毁该 owner 注册的 manager 本体（保证析构代码在 DLL 卸载前执行）。
 *
 * @note 全部接口仅允许 GUI 线程调用。
 */
class UIFRAME_EXPORT UiManager
{
public:
    /**
     * @brief 析构管理器
     *
     * 由 AppWindow 逆注册顺序 delete；派生类可在此释放自己持有的界面资源。
     */
    virtual ~UiManager();

    /**
     * @brief 获取管理器唯一 id
     * @return 全局唯一 id，如 "menu"/"dock"/"tray"
     */
    QString id() const;

    /**
     * @brief 回收某插件(owner)在本 manager 注册的全部资源
     * @param owner 资源归属名（插件 json name）
     * @note 纯虚接口，派生类需保证重复调用幂等
     */
    virtual void removeByOwner(const QString& owner) = 0;

    /**
     * @brief AppWindow 关闭前的回调
     *
     * 默认空实现；派生类可在此隐藏托盘、解除原生事件过滤器等。
     */
    virtual void shutdown();

    /**
     * @brief 按 id 取本管理器创建的 QAction（可选能力）
     * @param id 动作 id
     * @return 共享 QAction 指针；默认返回 nullptr
     * @note 持有 ActionPool 的区域 override 此方法即可接入 AppWindow::findAction(id)；
     *       只读引用，禁止 delete；挂到任意 QMenu/QToolBar 后状态天然同步。
     *       各区域自己创建、持有、销毁，不经过任何中枢管理器。
     */
    virtual QAction* action(const QString& id) const;

protected:
    /**
     * @brief 构造管理器
     * @param id 管理器唯一 id，注册到 AppWindow 时用于查找与去重
     */
    explicit UiManager(const QString& id);

private:
    Q_DISABLE_COPY(UiManager)

    QString m_id;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_UIMANAGER_H
