#ifndef QES_UI_TOOLBARMANAGER_H
#define QES_UI_TOOLBARMANAGER_H

#include "ActionPool.h"
#include "UiManager.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <Qt>

#include <cstddef>

class QAction;
class QToolBar;

namespace QES {
namespace ui {

class AppWindow;

/**
 * @brief 工具条区管理器（区域 id："toolbar"）
 *
 * 自己管理自己的动作池：QAction 由本管理器 createAction() 创建并持有；
 * 经 action(id) 取到同一 QAction 可挂到别处复用。支持四向工具条区域，
 * 同一区域内按 order 用 insertToolBar 稳定插入，全部增量装配。
 */
class UIFRAME_EXPORT ToolBarManager : public UiManager
{
public:
    /**
     * @brief 构造工具条区管理器
     * @param shell 所属主界面
     */
    explicit ToolBarManager(AppWindow* shell);

    /**
     * @brief 析构工具条区管理器
     *
     * QToolBar 由 QMainWindow 的父子体系销毁。
     */
    ~ToolBarManager();

    /**
     * @brief 注册一个工具条
     * @param id    工具条唯一 id
     * @param title 工具条标题
     * @param area  初始停靠区域
     * @param order 同区域内排序，值小者靠前
     * @param owner 资源归属名（插件 json name）
     * @return 注册成功返回 true；id 为空或 id 重复返回 false
     */
    bool addToolBar(const QString& id,
                    const QString& title,
                    Qt::ToolBarArea area = Qt::TopToolBarArea,
                    int order = 100,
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
     * @brief 把本池动作挂进工具条
     * @param toolBarId 目标工具条 id
     * @param actionId  动作 id，须由本管理器 createAction() 创建
     * @param order     工具条内排序，值小者靠前
     * @param owner     资源归属名（插件 json name）
     * @return 挂接成功返回 true；工具条/动作不存在或该工具条内已挂过返回 false
     */
    bool addAction(const QString& toolBarId,
                   const QString& actionId,
                   int order = 100,
                   const QString& owner = QString());

    /**
     * @brief 把任意 QAction 挂进工具条（配合 action(id) 获取接口跨区域复用）
     * @param toolBarId 目标工具条 id
     * @param action    已存在的 QAction，其 objectName() 用作引用 id
     * @param order     工具条内排序，值小者靠前
     * @param owner     资源归属名（插件 json name）
     * @return 挂接成功返回 true
     */
    bool addAction(const QString& toolBarId,
                   QAction* action,
                   int order = 100,
                   const QString& owner = QString());

    /**
     * @brief 在工具条中插入分隔符
     * @param toolBarId 目标工具条 id
     * @param order     工具条内排序，值小者靠前
     * @param owner     资源归属名（插件 json name）
     * @return 插入成功返回 true；工具条不存在返回 false
     */
    bool addSeparator(const QString& toolBarId,
                      int order = 100,
                      const QString& owner = QString());

    /**
     * @brief 移除工具条
     * @param id 工具条 id
     * @return 移除成功返回 true；工具条不存在返回 false
     */
    bool removeToolBar(const QString& id);

    /**
     * @brief 只摘除工具条中的动作引用
     * @param toolBarId 工具条 id
     * @param actionId  动作 id
     * @return 摘除成功返回 true；工具条或引用不存在返回 false
     * @note 不删除动作本体
     */
    bool removeAction(const QString& toolBarId, const QString& actionId);

    /**
     * @brief 查询工具条是否已注册
     * @param id 工具条 id
     * @return 已注册返回 true
     */
    bool contains(const QString& id) const;

    /**
     * @brief 获取全部工具条 id
     * @return 工具条 id 列表，按注册顺序排列
     */
    QStringList toolBarIds() const;

    /**
     * @brief 回收某插件的全部工具条资源
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现：删除该 owner 的工具条、清理其他工具条中
     *       该 owner 的动作引用与分隔符，最后销毁本池该 owner 的动作
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(ToolBarManager)

    struct Entry
    {
        QString  actionId;  ///< 分隔符为空
        bool     separator;
        int      order;
        QString  owner;
        QAction* action;
    };

    struct Bar
    {
        QString id;
        QString title;
        QString owner;
        Qt::ToolBarArea area;
        int     order;
        QToolBar* bar;
        QList<Entry> entries;
    };

    /**
     * @brief 查找工具条下标
     * @param id 工具条 id
     * @return 下标；不存在返回 -1
     */
    int indexOf(const QString& id) const;

    /**
     * @brief 在工具条条目中查找排序插入锚点
     * @param entries 条目列表
     * @param order   新条目的排序值
     * @return 首个 order 更大的条目的 QAction；没有则返回 nullptr
     */
    static QAction* findBefore(const QList<Entry>& entries, int order);

    /**
     * @brief 摘除所有工具条中对某动作的引用记录（不销毁动作本体）
     * @param actionId 动作 id
     */
    void detachFromBars(const QString& actionId);

    AppWindow*     m_window;
    ActionPool     m_pool;   ///< 本管理器自己的动作池
    QList<Bar> m_bars;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_TOOLBARMANAGER_H
