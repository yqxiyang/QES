#ifndef QES_UI_DOCKMANAGER_H
#define QES_UI_DOCKMANAGER_H

#include "UiFramework_global.h"

#include <QList>
#include <QString>

class QWidget;

namespace QES {
namespace ui {

class Shell;

/**
 * @brief 视图工厂
 *
 * 界面插件唯一需要接触 Qt 的地方：由它产出一个 QWidget。
 * 内部建议用 Reflection::create() 或自己的类创建视图，避免 Shell 依赖插件类型。
 */
struct UIFRAME_EXPORT ViewFactory
{
    virtual ~ViewFactory();
    virtual QWidget* create(QWidget* parent) = 0;
    /// 供日志与契约自检使用
    virtual QString className() const = 0;
};

enum DockArea
{
    DockLeft   = 0,
    DockRight  = 1,
    DockTop    = 2,
    DockBottom = 3
};

/**
 * @brief 停靠面板管理器
 *
 * 注册即生效：面板立刻被放进 Shell 对应的停靠区，
 * 因此插件加载顺序不影响界面正确性（顺序只由 order 决定插入先后）。
 *
 * @note ViewFactory 的生命周期由注册方负责，本类不持有其所有权。
 */
class UIFRAME_EXPORT DockManager
{
public:
    explicit DockManager(Shell* shell);
    ~DockManager();

    bool addDock(const QString& id,
                 const QString& title,
                 ViewFactory* factory,
                 int order = 100,
                 DockArea area = DockRight,
                 const QString& owner = QString());

    /// 按插件名批量摘除面板（插件卸载时调用）
    std::size_t removeDocksByOwner(const QString& owner);

    /// 注销一个面板
    bool removeDock(const QString& id);

    bool contains(const QString& id) const;

private:
    DockManager(const DockManager&);
    DockManager& operator=(const DockManager&);

    struct Item
    {
        QString  id;
        QString  owner;
        int      order;
        DockArea area;
        void*    dock; ///< QDockWidget*，头文件里不引入 QtWidgets 依赖
    };

    Shell*     m_shell;
    QList<Item> m_items;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_DOCKMANAGER_H
