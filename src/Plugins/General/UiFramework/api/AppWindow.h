#ifndef QES_UI_APPWINDOW_H
#define QES_UI_APPWINDOW_H

#include "UiFramework_global.h"

#include <QList>
#include <QMainWindow>
#include <QString>
#include <QStringList>

namespace QES {
namespace ui {

class UiManager;
class ActionManager;
class MenuManager;
class ToolBarManager;
class CentralManager;
class DockManager;
class StatusBarManager;
class WindowManager;
class TrayManager;
class AppWindowListener;

/**
 * @brief 主界面骨架（AppWindow）—— 开放扩展的界面基座
 *
 * AppWindow 只做四件事：
 *   1. 持有 UiManager 注册表（内置区域与外部扩展走同一机制）；
 *   2. 提供 addManager/manager(id)，新功能 = 新的 UiManager 子类，
 *      不需要修改 AppWindow 或 UiFrameworkPlugin 的任何代码（开闭原则）；
 *   3. removeByOwner(owner) 一键回收某插件的全部界面资源，
 *      包括该插件注册的 manager 本体；
 *   4. 维护 AppWindowListener 的就绪/关闭通知。
 *
 * 业务一律不在 AppWindow 里实现——插件通过管理器往上挂东西。
 *
 * @note 首次访问 lazily 创建，必须在 GUI 线程调用。
 */
class UIFRAME_EXPORT AppWindow : public QMainWindow
{
    Q_OBJECT

public:
    /// 进程内唯一的主界面；首次调用时创建
    static AppWindow* instance();

    /// 主动销毁（进程退出前调用，避免 QApplication 析构顺序问题）
    static void destroyWindow();

    /// 注册管理器；id 重复或为空时拒绝（失败不接管所有权，调用方自行释放）
    bool addManager(UiManager* manager, const QString& owner = QString());

    /// 按 id 取管理器，调用方自行 cast 到具体类型
    UiManager* manager(const QString& id) const;
    QStringList managerIds() const;

    /**
     * @brief 回收某插件的全部界面资源
     *
     * 先让所有 manager 清理该 owner 的资源，再 shutdown + delete 该 owner
     * 注册的 manager 本体（保证其析构代码在插件 DLL 卸载前执行）。
     * 内置 manager 的 owner 为空，永远不会被回收。
     */
    void removeByOwner(const QString& owner);

    /**
     * @brief 注册界面监听器
     *
     * 若 AppWindow 已就绪会立即回调 onWindowReady()，插件因此可以在自己的
     * init() 里注册，不必关心主界面是否已经创建。
     */
    bool addListener(AppWindowListener* listener);

    /// 注销监听器（不负责释放）
    bool removeListener(AppWindowListener* listener);

    // ---- 内置区域便捷访问器（外部扩展区域走 manager(id)，此处无需新增）----
    ActionManager*   actions() const;
    MenuManager*     menus() const;
    ToolBarManager*  toolBars() const;
    CentralManager*  central() const;
    DockManager*     docks() const;
    StatusBarManager* statusBarManager() const;
    WindowManager*   windowManager() const;
    TrayManager*     tray() const;

private:
    explicit AppWindow(QWidget* parent = nullptr);
    ~AppWindow();

    /// 关闭前遍历 AppWindowListener 的 onWindowCloseRequested 否决钩子
    void closeEvent(QCloseEvent* event) Q_DECL_OVERRIDE;

    Q_DISABLE_COPY(AppWindow)

    struct ManagerEntry
    {
        UiManager* manager;
        QString    owner;
    };

    QList<ManagerEntry>  m_managers;
    QList<AppWindowListener*> m_listeners;
};

} // namespace ui
} // namespace QES
#define QesApp QES::ui::AppWindow::instance()
#endif // QES_UI_APPWINDOW_H
