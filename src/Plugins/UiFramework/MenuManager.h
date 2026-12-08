#ifndef QES_UI_MENUMANAGER_H
#define QES_UI_MENUMANAGER_H

#include "ActionConsumer.h"
#include "UiManager.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <cstddef>

class QAction;
class QMenu;
class QMenuBar;

namespace QES {
namespace ui {

class AppWindow;

/**
 * @brief 菜单栏管理器（区域 id："menu"）
 *
 * 菜单项只是对 ActionManager 中动作的引用：同一动作可挂到多个菜单，
 * 勾选/禁用/隐藏状态由唯一的 QAction 保证同步。
 *
 * 支持多级子菜单与分隔符；全部增量装配（insertMenu/insertAction），
 * 不做全量重建，菜单展开状态与 QAction 身份不会丢失。
 *
 * 依赖顺序：先注册动作，再创建菜单，最后挂动作引用。
 */
class UIFRAME_EXPORT MenuManager : public UiManager, public ActionConsumer
{
public:
    explicit MenuManager(AppWindow* shell);
    ~MenuManager();

    /// 注册菜单；parentMenuId 为空时挂在菜单栏，否则作为父菜单的子菜单
    bool addMenu(const QString& id,
                 const QString& title,
                 int order = 100,
                 const QString& parentMenuId = QString(),
                 const QString& owner = QString());

    /// 把动作挂进菜单；菜单与动作都必须已存在，同一菜单内不重复
    bool addAction(const QString& menuId,
                   const QString& actionId,
                   int order = 100,
                   const QString& owner = QString());

    bool addSeparator(const QString& menuId,
                      int order = 100,
                      const QString& owner = QString());

    /// 删除菜单及其全部子菜单；不会删除 ActionManager 中的动作
    bool removeMenu(const QString& id);

    /// 只摘除菜单中的动作引用，不删除动作本体
    bool removeAction(const QString& menuId, const QString& actionId);

    bool contains(const QString& id) const;
    QStringList menuIds() const;

    /// UiManager：删除该 owner 的菜单，并清理其他菜单中该 owner 的引用与分隔符
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

    /// ActionConsumer：动作从仓库删除时，摘除所有菜单中的对应引用
    void detachAction(const QString& actionId) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(MenuManager)

    friend class ActionManager;

    enum EntryType { EntryAction = 0, EntrySeparator = 1, EntrySubMenu = 2 };

    struct Entry
    {
        QString  refId;   ///< EntryAction=动作id；EntrySubMenu=子菜单id；分隔符为空
        int      type;
        int      order;
        QString  owner;
        QAction* action;  ///< 动作引用=共享QAction；分隔符=独立QAction；子菜单=menuAction()
    };

    struct Menu
    {
        QString id;
        QString title;
        QString parentId;
        QString owner;
        int     order;
        QMenu*  menu;
        QList<Entry> entries;
    };

    int  indexOf(const QString& id) const;
    static QAction* findBefore(const QList<Entry>& entries, int order);
    void insertActionEntry(Menu& menu, Entry& entry);
    void collectWithDescendants(const QString& id, QStringList& ids) const;

    AppWindow*     m_window;
    /// 构造时缓存菜单栏：外部插件（Frameless）setMenuWidget 接管后，
    /// QMainWindow::menuBar() 可能返回空，缓存指针始终指向同一个 QMenuBar 对象
    QMenuBar*  m_menuBar;
    QList<Menu> m_menus;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_MENUMANAGER_H
