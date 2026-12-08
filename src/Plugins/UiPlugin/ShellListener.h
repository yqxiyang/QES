#ifndef QES_UI_SHELLLISTENER_H
#define QES_UI_SHELLLISTENER_H

#include "UiFramework_global.h"

namespace QES {
namespace ui {

class Shell;

/**
 * @brief 主界面监听器
 *
 * 插件不需要继承任何"UI 插件基类"，只要实现本接口并注册到 Shell，
 * 就能在 onShellReady() 里通过各区域 manager（ActionManager / MenuManager /
 * ToolBarManager / CentralManager / DockManager / StatusBarManager /
 * WindowManager）往主界面挂内容；也可以用 Shell::addManager() 注册自己
 * 的 UiManager 子类（托盘、无边框等），无需修改 UiPlugin。
 *
 * 用法（插件自己的 init() 里）：
 *   QES::ui::Shell::instance()->addListener(myListener);
 *
 * @note 注册时如果 Shell 已经就绪，会立即回调 onShellReady()，
 *       所以插件加载顺序不影响结果。
 *       插件卸载时调用 Shell::removeByOwner(owner) 即可一键回收资源。
 */
class UIFRAME_EXPORT ShellListener
{
public:
    virtual ~ShellListener();

    /// 主界面可用：在这里用 shell 的 manager 注册菜单/工具条/面板
    virtual void onShellReady(Shell& shell) = 0;

    /// 主界面销毁前：清理自己持有的界面资源（默认不做）
    virtual void onShellClosing(Shell& shell);
};

} // namespace ui
} // namespace QES

#endif // QES_UI_SHELLLISTENER_H
