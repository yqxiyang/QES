#ifndef QES_UI_TOOLBARMANAGER_H
#define QES_UI_TOOLBARMANAGER_H

#include "ActionConsumer.h"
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
 * 与菜单共享 ActionManager 中的同一份 QAction；支持四向工具条区域，
 * 同一区域内按 order 用 insertToolBar 稳定插入，全部增量装配。
 */
class UIFRAME_EXPORT ToolBarManager : public UiManager, public ActionConsumer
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
     * @brief 把动作挂进工具条
     * @param toolBarId 目标工具条 id
     * @param actionId  动作 id，须已在 ActionManager 注册
     * @param order     工具条内排序，值小者靠前
     * @param owner     资源归属名（插件 json name）
     * @return 挂接成功返回 true；工具条/动作不存在或该工具条内已挂过返回 false
     */
    bool addAction(const QString& toolBarId,
                   const QString& actionId,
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
     * @note UiManager 接口实现：删除该 owner 的工具条，并清理其他工具条中
     *       该 owner 的动作引用与分隔符
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

    /**
     * @brief 动作从仓库删除时，摘除所有工具条中的对应引用
     * @param actionId 即将删除的动作 id
     * @note ActionConsumer 接口实现
     */
    void detachAction(const QString& actionId) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(ToolBarManager)

    friend class ActionManager;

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

    AppWindow*     m_window;
    QList<Bar> m_bars;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_TOOLBARMANAGER_H
