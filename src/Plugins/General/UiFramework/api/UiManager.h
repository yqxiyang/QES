#ifndef QES_UI_UIMANAGER_H
#define QES_UI_UIMANAGER_H

#include "UiFramework_global.h"

#include <QString>

namespace QES {
namespace ui {

/**
 * @brief 界面管理器抽象基类（框架的稳定扩展点）
 *
 * AppWindow 只认识本接口，不认识任何具体区域：
 *   - 内置区域（菜单/工具条/中央区/Dock/状态栏/窗口/动作）由 UiFrameworkPlugin 注册；
 *   - 外部扩展（托盘、无边框等）由各自插件实现子类并 addManager() 注册，
 *     新增功能不需要修改 UiFrameworkPlugin 任何代码（开闭原则）。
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
    virtual ~UiManager();

    /// 全局唯一 id："action"/"menu"/"dock"/"tray"/…
    QString id() const;

    /// 回收某插件(owner)在本 manager 注册的全部资源
    virtual void removeByOwner(const QString& owner) = 0;

    /// AppWindow 关闭前回调（默认空实现）
    virtual void shutdown();

protected:
    explicit UiManager(const QString& id);

private:
    Q_DISABLE_COPY(UiManager)

    QString m_id;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_UIMANAGER_H
