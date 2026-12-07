#ifndef QES_UI_ACTIONMANAGER_H
#define QES_UI_ACTIONMANAGER_H

#include "UiFramework_global.h"

#include <QList>
#include <QPair>
#include <QString>

namespace QES {
namespace ui {

class Shell;

/**
 * @brief 动作出现的位置（参考 MagicDraw ActionsManager 的类别机制）
 */
enum ActionPlace
{
    PlaceMenu    = 0x01, ///< 主菜单
    PlaceToolBar = 0x02, ///< 工具条
    PlaceContext = 0x04  ///< 右键菜单（当前仅登记，尚未装配）
};

/**
 * @brief 一个动作的描述
 *
 * 回调使用裸函数指针 + void* 上下文，避免跨 DLL 传递 std::function 的
 * 模板实例化问题；调用方在 handler 内自行做类型转换即可。
 */
struct UIFRAME_EXPORT ActionDesc
{
    QString id;         ///< 唯一标识，用于查找与去重
    QString text;       ///< 显示文本
    QString iconPath;   ///< 图标资源路径，可为空
    QString shortcut;   ///< 快捷键，如 "Ctrl+R"，可为空
    int     order;      ///< 同类内的排序，小的在前
    void  (*handler)(void* context); ///< 触发回调
    void*   context;    ///< 回调上下文，通常是插件对象指针
    bool    checkable;  ///< 是否可勾选

    ActionDesc();
};

/**
 * @brief 一个动作类别
 */
struct UIFRAME_EXPORT ActionCategory
{
    QString id;
    QString title;
    int     place;
    int     order;
    QList<QPair<ActionDesc, QString> > actions; ///< (动作, 所属插件名)

    ActionCategory();
};

/**
 * @brief 动作注册表
 *
 * 插件只描述"动作属于哪个类别"，菜单栏与工具条由 Shell 统一生成，
 * 插件不需要知道自己的动作被摆到界面的哪个位置。
 *
 * @note 变更会立即触发 Shell::rebuild()，因此插件可以在任意时刻注册。
 */
class UIFRAME_EXPORT ActionManager
{
public:
    explicit ActionManager(Shell* shell);
    ~ActionManager();

    /// 注册类别；已存在同名类别时返回 false
    bool addCategory(const QString& id, const QString& title, int place, int order = 100);

    /// 注册动作；类别不存在或 id 重复时返回 false
    bool addAction(const QString& categoryId,
                   const ActionDesc& desc,
                   const QString& owner = QString());

    /// 按插件名批量摘除动作（插件卸载时调用）
    std::size_t removeActionsByOwner(const QString& owner);

    /// 供 Shell 重建界面时读取
    const QList<ActionCategory>& categories() const;

private:
    ActionManager(const ActionManager&);
    ActionManager& operator=(const ActionManager&);

    Shell*                m_shell;
    QList<ActionCategory> m_categories;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_ACTIONMANAGER_H
