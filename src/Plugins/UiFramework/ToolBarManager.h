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
    explicit ToolBarManager(AppWindow* shell);
    ~ToolBarManager();

    bool addToolBar(const QString& id,
                    const QString& title,
                    Qt::ToolBarArea area = Qt::TopToolBarArea,
                    int order = 100,
                    const QString& owner = QString());

    /// 工具条与动作都必须已存在，同一工具条内不重复
    bool addAction(const QString& toolBarId,
                   const QString& actionId,
                   int order = 100,
                   const QString& owner = QString());

    bool addSeparator(const QString& toolBarId,
                      int order = 100,
                      const QString& owner = QString());

    bool removeToolBar(const QString& id);

    /// 只摘除引用，不删除动作本体
    bool removeAction(const QString& toolBarId, const QString& actionId);

    bool contains(const QString& id) const;
    QStringList toolBarIds() const;

    /// UiManager：删除该 owner 的工具条，并清理其他工具条中该 owner 的引用与分隔符
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

    /// ActionConsumer：动作从仓库删除时，摘除所有工具条中的对应引用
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

    int indexOf(const QString& id) const;
    static QAction* findBefore(const QList<Entry>& entries, int order);

    AppWindow*     m_window;
    QList<Bar> m_bars;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_TOOLBARMANAGER_H
