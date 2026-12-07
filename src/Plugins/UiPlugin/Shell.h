#ifndef QES_UI_SHELL_H
#define QES_UI_SHELL_H

#include "UiFramework_global.h"

#include <QList>
#include <QMainWindow>
#include <QString>

class QTabWidget;
class QToolBar;

namespace QES {
namespace ui {

class ActionManager;
class DockManager;
class ShellListener;
struct ViewFactory;

/**
 * @brief 主界面骨架（Shell）
 *
 * 职责只有三件事：
 *   1. 持有 ActionManager / DockManager，供插件注册；
 *   2. 把注册结果装配成菜单栏、工具条、停靠面板；
 *   3. 提供中央页签区与状态栏。
 *
 * 业务一律不在 Shell 里实现——插件通过管理器往上挂东西，
 * 因此后续新增界面不需要改 Shell。
 *
 * @note 首次访问 lazily 创建，必须在 GUI 线程调用。
 */
class UIFRAME_EXPORT Shell : public QMainWindow
{
    Q_OBJECT

public:
    /// 进程内唯一的主界面；首次调用时创建
    static Shell* instance();

    /// 主动销毁（进程退出前调用，避免 QApplication 析构顺序问题）
    static void destroyShell();

    ActionManager* actions() const;
    DockManager*   docks() const;

    /**
     * @brief 注册界面监听器
     *
     * 若 Shell 已就绪会立即回调 onShellReady()，插件因此可以在自己的
     * init() 里注册，不必关心主界面是否已经创建。
     */
    bool addListener(ShellListener* listener);

    /// 注销监听器（不负责释放）
    bool removeListener(ShellListener* listener);

    /// 往中央页签区加一页
    bool addPage(const QString& id, const QString& title, ViewFactory* factory);

    /// 状态栏提示
    void setStatusText(const QString& text);

    /// 动作表变化后重建菜单与工具条（ActionManager 内部自动调用）
    void rebuild();

private:
    explicit Shell(QWidget* parent = nullptr);
    ~Shell();

    Shell(const Shell&);
    Shell& operator=(const Shell&);

    ActionManager*          m_actions;
    DockManager*            m_docks;
    QTabWidget*             m_tabs;
    QList<QToolBar*>        m_toolbars;
    QList<ShellListener*>   m_listeners;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_SHELL_H
