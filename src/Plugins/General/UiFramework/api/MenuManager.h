#ifndef QES_UI_MENUMANAGER_H
#define QES_UI_MENUMANAGER_H

#include "ActionPool.h"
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
 * 自己管理自己的动作池：QAction 由本管理器 createAction() 创建并持有，
 * 挂进菜单只是引用本池对象；也可经 action(id) 取到同一 QAction 挂到别处复用，
 * 勾选/禁用/隐藏状态由唯一的 QAction 保证同步。
 *
 * 支持多级子菜单与分隔符；全部增量装配（insertMenu/insertAction），
 * 不做全量重建，菜单展开状态与 QAction 身份不会丢失。
 */
class UIFRAME_EXPORT MenuManager : public UiManager
{
public:
    /**
     * @brief 构造菜单栏管理器
     * @param shell 所属主界面，构造时缓存其菜单栏
     */
    explicit MenuManager(AppWindow* shell);

    /**
     * @brief 析构菜单栏管理器
     *
     * QMenu 的 parent 是菜单栏或父菜单，由 Qt 父子体系统一销毁。
     */
    ~MenuManager();

    /**
     * @brief 注册菜单
     * @param id           菜单唯一 id
     * @param title        菜单显示文本
     * @param order        同级排序，值小者靠前
     * @param parentMenuId 父菜单 id；为空时挂在菜单栏顶层
     * @param owner        资源归属名（插件 json name）
     * @return 注册成功返回 true；id 为空、id 重复或父菜单不存在返回 false
     */
    bool addMenu(const QString& id,
                 const QString& title,
                 int order = 100,
                 const QString& parentMenuId = QString(),
                 const QString& owner = QString());

    /**
     * @brief 创建并纳入本管理器的动作池（自己管理自己）
     * @param desc  动作描述（id 必填且池内唯一）
     * @param owner 资源归属名（插件 json name）
     * @return 创建成功返回 true；id 为空或已存在返回 false
     */
    bool createAction(const ActionDesc& desc, const QString& owner = QString());

    /**
     * @brief 按 id 取本管理器创建的 QAction（对外获取接口）
     * @return 共享 QAction 指针；不存在返回 nullptr；禁止 delete
     */
    QAction* action(const QString& id) const Q_DECL_OVERRIDE;

    /**
     * @brief 把本池动作挂进菜单
     * @param menuId   目标菜单 id
     * @param actionId 动作 id，须由本管理器 createAction() 创建
     * @param order    菜单内排序，值小者靠前
     * @param owner    资源归属名（插件 json name）
     * @return 挂接成功返回 true；菜单/动作不存在或该菜单内已挂过返回 false
     */
    bool addAction(const QString& menuId,
                   const QString& actionId,
                   int order = 100,
                   const QString& owner = QString());

    /**
     * @brief 把任意 QAction 挂进菜单（配合 action(id) 获取接口跨区域复用）
     * @param menuId 目标菜单 id
     * @param action 已存在的 QAction，其 objectName() 用作引用 id
     * @param order  菜单内排序，值小者靠前
     * @param owner  资源归属名（插件 json name）
     * @return 挂接成功返回 true
     */
    bool addAction(const QString& menuId,
                   QAction* action,
                   int order = 100,
                   const QString& owner = QString());

    /**
     * @brief 在菜单中插入分隔符
     * @param menuId 目标菜单 id
     * @param order  菜单内排序，值小者靠前
     * @param owner  资源归属名（插件 json name）
     * @return 插入成功返回 true；菜单不存在返回 false
     */
    bool addSeparator(const QString& menuId,
                      int order = 100,
                      const QString& owner = QString());

    /**
     * @brief 删除菜单及其全部子菜单
     * @param id 菜单 id
     * @return 删除成功返回 true；菜单不存在返回 false
     * @note 只摘除菜单引用，不删除本管理器动作池中的 QAction
     */
    bool removeMenu(const QString& id);

    /**
     * @brief 只摘除菜单中的动作引用
     * @param menuId   菜单 id
     * @param actionId 动作 id
     * @return 摘除成功返回 true；菜单或引用不存在返回 false
     * @note 不删除动作本体
     */
    bool removeAction(const QString& menuId, const QString& actionId);

    /**
     * @brief 查询菜单是否已注册
     * @param id 菜单 id
     * @return 已注册返回 true
     */
    bool contains(const QString& id) const;

    /**
     * @brief 获取全部菜单 id
     * @return 菜单 id 列表，按注册顺序排列
     */
    QStringList menuIds() const;

    /**
     * @brief 回收某插件的全部菜单资源
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现：删除该 owner 的菜单、清理其他菜单中
     *       该 owner 的动作引用与分隔符，最后销毁本池该 owner 的动作
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(MenuManager)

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

    /**
     * @brief 查找菜单下标
     * @param id 菜单 id
     * @return 下标；不存在返回 -1
     */
    int  indexOf(const QString& id) const;

    /**
     * @brief 在同级条目中查找排序插入锚点
     * @param entries 同级条目列表
     * @param order   新条目的排序值
     * @return 首个 order 更大的条目的 QAction；没有则返回 nullptr
     */
    static QAction* findBefore(const QList<Entry>& entries, int order);

    /**
     * @brief 按 order 把条目插入菜单并登记
     * @param menu  目标菜单
     * @param entry 待插入条目（动作或分隔符）
     */
    void insertActionEntry(Menu& menu, Entry& entry);

    /**
     * @brief 摘除所有菜单中对某动作的引用记录（不销毁动作本体）
     * @param actionId 动作 id
     */
    void detachFromMenus(const QString& actionId);

    /**
     * @brief 递归收集菜单自身与全部后代 id
     * @param id  起始菜单 id
     * @param ids 输出列表，已包含的 id 不重复收集
     */
    void collectWithDescendants(const QString& id, QStringList& ids) const;

    AppWindow*     m_window;
    ActionPool     m_pool;   ///< 本管理器自己的动作池
    /// 构造时缓存菜单栏：外部插件（Frameless）setMenuWidget 接管后，
    /// QMainWindow::menuBar() 可能返回空，缓存指针始终指向同一个 QMenuBar 对象
    QMenuBar*  m_menuBar;
    QList<Menu> m_menus;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_MENUMANAGER_H
