#ifndef QES_UI_DOCKMANAGER_H
#define QES_UI_DOCKMANAGER_H

#include "UiManager.h"
#include "ViewFactory.h"

#include <QList>
#include <QString>

#include <cstddef>

class QDockWidget;
class QWidget;

namespace QES {
namespace ui {

class AppWindow;

enum DockArea
{
    DockLeft   = 0,
    DockRight  = 1,
    DockTop    = 2,
    DockBottom = 3
};

/**
 * @brief 停靠面板管理器（区域 id："dock"）
 *
 * 注册即生效：面板立刻被放进 AppWindow 对应的停靠区，
 * 因此插件加载顺序不影响界面正确性。
 *
 * @note QMainWindow 没有 Dock 任意位置插入 API，order 仅作元数据保留，
 *       不为排序重排 Dock（避免破坏用户布局）；Dock 增强由后续专门插件承担。
 */
class UIFRAME_EXPORT DockManager : public UiManager
{
public:
    /**
     * @brief 构造停靠面板管理器
     * @param shell 所属主界面
     */
    explicit DockManager(AppWindow* shell);

    /**
     * @brief 析构停靠面板管理器
     *
     * QDockWidget 由 QMainWindow 的父子体系销毁。
     */
    ~DockManager();

    /**
     * @brief 注册一个停靠面板
     * @param id      面板唯一 id
     * @param title   面板标题
     * @param factory 视图工厂，create() 产出的 QWidget 作为面板内容
     * @param order   排序元数据，目前仅保留不参与重排
     * @param area    初始停靠区域
     * @param owner   资源归属名（插件 json name）
     * @return 注册成功返回 true；id 为空、id 重复、factory 为空或创建失败返回 false
     */
    bool addDock(const QString& id,
                 const QString& title,
                 ViewFactory* factory,
                 int order = 100,
                 DockArea area = DockRight,
                 const QString& owner = QString());

    /**
     * @brief 注销一个停靠面板
     * @param id 面板 id
     * @return 注销成功返回 true；面板不存在返回 false
     */
    bool removeDock(const QString& id);

    /**
     * @brief 按插件名批量摘除停靠面板
     * @param owner 资源归属名（插件 json name）
     * @return 实际移除的面板数量
     */
    std::size_t removeDocksByOwner(const QString& owner);

    /**
     * @brief 显示指定面板
     * @param id 面板 id
     * @return 操作成功返回 true；面板不存在返回 false
     */
    bool showDock(const QString& id);

    /**
     * @brief 隐藏指定面板
     * @param id 面板 id
     * @return 操作成功返回 true；面板不存在返回 false
     */
    bool hideDock(const QString& id);

    /**
     * @brief 切换指定面板的显示/隐藏
     * @param id 面板 id
     * @return 操作成功返回 true；面板不存在返回 false
     */
    bool toggleDock(const QString& id);

    /**
     * @brief 移动停靠区域，保持原有可见性
     * @param id   面板 id
     * @param area 目标停靠区域
     * @return 操作成功返回 true；面板不存在返回 false
     */
    bool setDockArea(const QString& id, DockArea area);

    /**
     * @brief 查询面板是否可见
     * @param id 面板 id
     * @return 面板存在且可见返回 true
     */
    bool isVisible(const QString& id) const;

    /**
     * @brief 查询面板是否已注册
     * @param id 面板 id
     * @return 已注册返回 true
     */
    bool contains(const QString& id) const;

    /**
     * @brief 回收某插件的全部停靠面板
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现，内部转调 removeDocksByOwner
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(DockManager)

    struct Item
    {
        QString  id;
        QString  owner;
        int      order;
        DockArea area;
        QDockWidget* dock;
    };

    /**
     * @brief 查找面板下标
     * @param id 面板 id
     * @return 下标；不存在返回 -1
     */
    int indexOf(const QString& id) const;

    AppWindow*      m_window;
    QList<Item> m_items;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_DOCKMANAGER_H
