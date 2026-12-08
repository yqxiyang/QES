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
    explicit DockManager(AppWindow* shell);
    ~DockManager();

    bool addDock(const QString& id,
                 const QString& title,
                 ViewFactory* factory,
                 int order = 100,
                 DockArea area = DockRight,
                 const QString& owner = QString());

    /// 注销一个面板
    bool removeDock(const QString& id);

    /// 按插件名批量摘除面板
    std::size_t removeDocksByOwner(const QString& owner);

    bool showDock(const QString& id);
    bool hideDock(const QString& id);
    bool toggleDock(const QString& id);

    /// 移动停靠区域，保持原有可见性
    bool setDockArea(const QString& id, DockArea area);

    bool isVisible(const QString& id) const;
    bool contains(const QString& id) const;

    /// UiManager：按 owner 回收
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

    int indexOf(const QString& id) const;

    AppWindow*      m_window;
    QList<Item> m_items;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_DOCKMANAGER_H
