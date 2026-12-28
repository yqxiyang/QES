#ifndef QES_UI_APPWINDOW_H
#define QES_UI_APPWINDOW_H

#include "UiFramework_global.h"

#include <QAction>
#include <QList>
#include <QMainWindow>
#include <QString>
#include <QStringList>

namespace QES {
namespace ui {

class UiManager;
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
    /**
     * @brief 获取进程内唯一的主界面
     * @return 主界面指针；首次调用时创建
     * @note 必须在 GUI 线程调用
     */
    static AppWindow* instance();

    /**
     * @brief 主动销毁主界面
     *
     * 进程退出前调用，避免 QApplication 析构顺序导致的 Widgets 访问崩溃。
     * 析构时会依次通知 AppWindowListener，并逆序 shutdown + delete 全部管理器。
     *
     * @note 销毁后 instance() 会重新创建新的主界面
     */
    static void destroyWindow();

    /**
     * @brief 注册界面管理器
     * @param manager 管理器对象；注册成功后所有权移交 AppWindow
     * @param owner   资源归属名（插件 json name），为空表示内置区域，不随插件卸载回收
     * @return 注册成功返回 true；manager 为空、id 为空、id 重复时返回 false
     * @note 失败时不接管所有权，调用方需自行释放；各区域自带动作池，注册顺序无强依赖
     */
    bool addManager(UiManager* manager, const QString& owner = QString());

    /**
     * @brief 按 id 查找界面管理器
     * @param id 管理器 id（如 "action"/"menu"/"dock"/"tray"）
     * @return 找到返回管理器指针，否则返回 nullptr
     * @note 调用方自行 cast 到具体类型
     */
    UiManager* manager(const QString& id) const;

    /**
     * @brief 获取全部已注册管理器的 id
     * @return id 列表，按注册顺序排列
     */
    QStringList managerIds() const;

    /**
     * @brief 回收某插件的全部界面资源
     *
     * 先让所有 manager 清理该 owner 的资源，再 shutdown + delete 该 owner
     * 注册的 manager 本体（保证其析构代码在插件 DLL 卸载前执行）。
     * 内置 manager 的 owner 为空，永远不会被回收。
     *
     * @param owner 资源归属名（插件 json name）；为空时直接返回
     */
    void removeByOwner(const QString& owner);

    /**
     * @brief 注册界面监听器
     *
     * 若 AppWindow 已就绪会立即回调 onWindowReady()，插件因此可以在自己的
     * init() 里注册，不必关心主界面是否已经创建。
     *
     * @param listener 监听器对象；所有权仍归调用方，AppWindow 只保存指针
     * @return 注册成功返回 true；listener 为空或已注册过返回 false
     */
    bool addListener(AppWindowListener* listener);

    /**
     * @brief 注销界面监听器
     * @param listener 要注销的监听器
     * @return 注销成功返回 true；未注册过返回 false
     * @note 只摘除注册关系，不负责释放 listener
     */
    bool removeListener(AppWindowListener* listener);

    // ---- 内置区域便捷访问器（外部扩展区域走 manager(id)，此处无需新增）----

    /**
     * @brief 按 id 跨区域查找 QAction（对外获取接口）
     * @param id 动作 id
     * @return 首个匹配的共享 QAction；未找到返回 nullptr
     * @note 遍历各区域 UiManager 的 action(id)；只读引用，禁止 delete；
     *       无中枢创建、无注册通知、无注册顺序依赖
     */
    QAction* findAction(const QString& id) const;

    /**
     * @brief 取菜单栏管理器
     * @return 菜单管理器指针；未注册时返回 nullptr
     */
    MenuManager*     menus() const;

    /**
     * @brief 取工具条区管理器
     * @return 工具条管理器指针；未注册时返回 nullptr
     */
    ToolBarManager*  toolBars() const;

    /**
     * @brief 取中央区域管理器
     * @return 中央区管理器指针；未注册时返回 nullptr
     */
    CentralManager*  central() const;

    /**
     * @brief 取停靠面板管理器
     * @return 停靠管理器指针；未注册时返回 nullptr
     */
    DockManager*     docks() const;

    /**
     * @brief 取状态栏管理器
     * @return 状态栏管理器指针；未注册时返回 nullptr
     */
    StatusBarManager* statusBarManager() const;

    /**
     * @brief 取窗口管理器
     * @return 窗口管理器指针；未注册时返回 nullptr
     */
    WindowManager*   windowManager() const;

    /**
     * @brief 取系统托盘管理器
     * @return 托盘管理器指针；未注册时返回 nullptr
     */
    TrayManager*     tray() const;


    /**
     * @brief 设置主界面准入（是否允许显示主界面）
     * @param allowed true 允许；false 时 showMode() 不产生任何显示动作
     *
     * 用于"登录前只显示登录窗"这类首屏门禁：依赖 UiFramework 的能力插件
     * 在自己的 init() 里置 false，登录成功后再置 true 并请求 showMode。
     * 默认 true，未接入门禁时框架行为与原来完全一致。
     * @note 显示动作始终由 AppWindow::showMode() 执行，本开关只做准入判定
     */
    void setMainWindowAccess(bool allowed);

    /// 主界面当前是否准入（默认 true）
    bool mainWindowAccess() const;

    /**
     * @brief 按 mode 显示主界面（准入关闭时直接返回）
     * @param mode normal / maximized / fullscreen / auto
     */
    void showMode(const QString &mode);

private:
    /**
     * @brief 构造主界面
     * @param parent 父窗口，通常为空（主窗口无父）
     * @note 单例，禁止外部直接构造，请使用 instance()
     */
    explicit AppWindow(QWidget* parent = nullptr);

    /**
     * @brief 析构主界面
     *
     * 先快照通知全部监听器 onWindowClosing()，再逆注册顺序
     * shutdown + delete 各管理器。
     */
    ~AppWindow();

    /**
     * @brief 处理窗口关闭事件
     * @param event 关闭事件对象
     *
     * 遍历 AppWindowListener 的 onWindowCloseRequested 否决钩子，
     * 任一监听器返回 false 则 ignore() 取消本次关闭。
     */
    void closeEvent(QCloseEvent* event) Q_DECL_OVERRIDE;

    Q_DISABLE_COPY(AppWindow)

    struct ManagerEntry
    {
        UiManager* manager;
        QString    owner;
    };

    QList<ManagerEntry>  m_managers;
    QList<AppWindowListener*> m_listeners;
    bool m_mainWindowAccess = true;
};

} // namespace ui
} // namespace QES
#define QesApp QES::ui::AppWindow::instance()
#endif // QES_UI_APPWINDOW_H
