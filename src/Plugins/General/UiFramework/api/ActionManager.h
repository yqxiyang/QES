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

    /**
     * @brief 构造动作描述
     *
     * 各字段取默认值：不可勾选、可用、可见、未勾选，回调与上下文为空。
     */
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
    /**
     * @brief 构造动作仓库
     * @param shell 所属主界面，QAction 以它为父对象
     */
    explicit ActionManager(AppWindow* shell);

    /**
     * @brief 析构动作仓库
     *
     * 动作 QAction 由 QObject 父子体系销毁，无需逐个释放。
     */
    ~ActionManager();

    /**
     * @brief 注册一个动作
     * @param desc  动作描述（id 必填且全局唯一）
     * @param owner 资源归属名（插件 json name），为空表示内置动作
     * @return 注册成功返回 true；desc.id 为空或 id 已存在返回 false
     */
    bool addAction(const ActionDesc& desc, const QString& owner = QString());

    /**
     * @brief 删除动作
     * @param id 动作 id
     * @return 删除成功返回 true；动作不存在返回 false
     * @note 先摘除菜单/工具条中的引用，再销毁 QAction
     */
    bool removeAction(const QString& id);

    /**
     * @brief 按插件名批量摘除动作
     * @param owner 资源归属名（插件 json name）
     * @return 实际删除的动作数量
     */
    std::size_t removeActionsByOwner(const QString& owner);

    /**
     * @brief 判断动作是否已注册
     * @param id 动作 id
     * @return 存在返回 true
     */
    bool contains(const QString& id) const;

    /**
     * @brief 获取全部动作 id
     * @return 动作 id 列表，按注册顺序排列
     */
    QStringList actionIds() const;

    /**
     * @brief 获取动作描述，并同步当前 enabled/visible/checked 状态
     * @param id 动作 id
     * @return 同步后的描述；动作不存在时返回空 id 的默认对象
     */
    ActionDesc actionDesc(const QString& id) const;

    /**
     * @brief 程序触发动作回调
     * @param id 动作 id
     * @return 触发成功返回 true；动作不存在或已禁用返回 false
     */
    bool trigger(const QString& id);

    /**
     * @brief 设置动作可用状态
     * @param id      动作 id
     * @param enabled 是否可用
     * @return 设置成功返回 true；动作不存在返回 false
     */
    bool setEnabled(const QString& id, bool enabled);

    /**
     * @brief 设置动作可见状态
     * @param id      动作 id
     * @param visible 是否可见
     * @return 设置成功返回 true；动作不存在返回 false
     */
    bool setVisible(const QString& id, bool visible);

    /**
     * @brief 设置动作勾选状态
     * @param id      动作 id
     * @param checked 是否勾选
     * @return 设置成功返回 true；动作不存在或非 checkable 动作返回 false
     */
    bool setChecked(const QString& id, bool checked);

    /**
     * @brief 查询动作是否可用
     * @param id 动作 id
     * @return 可用返回 true；动作不存在返回 false
     */
    bool isEnabled(const QString& id) const;

    /**
     * @brief 查询动作是否可见
     * @param id 动作 id
     * @return 可见返回 true；动作不存在返回 false
     */
    bool isVisible(const QString& id) const;

    /**
     * @brief 查询动作是否勾选
     * @param id 动作 id
     * @return 已勾选返回 true；动作不存在返回 false
     */
    bool isChecked(const QString& id) const;

    /**
     * @brief 回收某插件的全部动作
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现，内部转调 removeActionsByOwner
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

    /**
     * @brief 按 id 取底层共享 QAction
     * @param id 动作 id
     * @return 共享 QAction 指针；动作不存在返回 nullptr
     * @note 只读引用，禁止 delete；菜单/工具条/托盘等区域挂接同一动作，状态天然同步
     */
    QAction* action(const QString& id) const;

private:
    Q_DISABLE_COPY(ActionManager)

    friend class MenuManager;
    friend class ToolBarManager;

    struct Item
    {
        ActionDesc desc;
        QString    owner;
        QAction*   action;
    };

    /**
     * @brief 查找动作下标
     * @param id 动作 id
     * @return 下标；不存在返回 -1
     */
    int indexOf(const QString& id) const;

    AppWindow*     m_window;
    QList<Item> m_items;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_ACTIONMANAGER_H
