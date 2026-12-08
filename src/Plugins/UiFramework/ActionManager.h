#ifndef QES_UI_ACTIONMANAGER_H
#define QES_UI_ACTIONMANAGER_H

#include "UiManager.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <cstddef>

class QAction;

namespace QES {
namespace tray { class TrayManager; }
namespace ui {

class AppWindow;

/**
 * @brief 一个动作的描述
 *
 * 回调使用裸函数指针 + void* 上下文，避免跨 DLL 传递 std::function 的
 * 模板实例化问题；调用方在 handler 内自行做类型转换即可。
 *
 * 动作 id 全局唯一；显示顺序(order)不在此处，由菜单/工具条的引用项决定。
 */
struct UIFRAME_EXPORT ActionDesc
{
    QString id;         ///< 唯一标识，用于查找与去重
    QString text;       ///< 显示文本
    QString iconPath;   ///< 图标资源路径，可为空
    QString shortcut;   ///< 快捷键，如 "Ctrl+R"，可为空
    void  (*handler)(void* context); ///< 触发回调
    void*   context;    ///< 回调上下文，通常是插件对象指针
    bool    checkable;  ///< 是否可勾选
    bool    enabled;    ///< 初始可用状态
    bool    visible;    ///< 初始可见状态
    bool    checked;    ///< 初始勾选状态（仅 checkable 有意义）

    ActionDesc();
};

/**
 * @brief 动作仓库与状态中心（区域 id："action"）
 *
 * 每个动作只创建一份 QAction（parent 为 AppWindow），菜单栏与工具条按动作 id
 * 引用同一份对象，勾选/禁用/隐藏状态在各区域天然同步。
 *
 * 删除动作时会先通知菜单/工具条摘除引用，再销毁 QAction。
 */
class UIFRAME_EXPORT ActionManager : public UiManager
{
public:
    explicit ActionManager(AppWindow* shell);
    ~ActionManager();

    bool addAction(const ActionDesc& desc, const QString& owner = QString());

    /// 删除动作：先摘除菜单/工具条中的引用，再销毁 QAction
    bool removeAction(const QString& id);

    /// 按插件名批量摘除动作
    std::size_t removeActionsByOwner(const QString& owner);

    bool contains(const QString& id) const;
    QStringList actionIds() const;

    /// 返回同步了当前 enabled/visible/checked 状态的描述；不存在时返回空 id 的默认对象
    ActionDesc actionDesc(const QString& id) const;

    /// 程序触发；动作不存在或已禁用时返回 false
    bool trigger(const QString& id);

    bool setEnabled(const QString& id, bool enabled);
    bool setVisible(const QString& id, bool visible);
    /// 非 checkable 动作返回 false
    bool setChecked(const QString& id, bool checked);

    bool isEnabled(const QString& id) const;
    bool isVisible(const QString& id) const;
    bool isChecked(const QString& id) const;

    /// UiManager：按 owner 回收
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(ActionManager)

    /// 仅供菜单/工具条装配时取底层 QAction，不进入公共 API
    QAction* action(const QString& id) const;

    friend class MenuManager;
    friend class ToolBarManager;
    friend class QES::tray::TrayManager;

    struct Item
    {
        ActionDesc desc;
        QString    owner;
        QAction*   action;
    };

    int indexOf(const QString& id) const;

    AppWindow*     m_window;
    QList<Item> m_items;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_ACTIONMANAGER_H
