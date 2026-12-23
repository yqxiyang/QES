#ifndef QES_UI_ACTIONPOOL_H
#define QES_UI_ACTIONPOOL_H

#include "UiFramework_global.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <cstddef>
#include <functional>

class QAction;
class QObject;

namespace QES {
namespace ui {

/**
 * @brief 动作触发回调包装（header-only）
 *
 * 统一承接三种写法，赋值给 ActionDesc::handler 时无需额外适配：
 *   - 普通/静态函数：  quit.handler = &onQuit;
 *   - lambda / std::function：任意 void(void*) 可调用对象
 *   - 成员函数：      showWindow.handler = &TrayManager::onShowWindow;
 *     此时 desc.context 即成员函数所属对象，回调时原样作为参数传入。
 *
 * @note 成员函数形式不接管对象生命周期：动作销毁或对象析构前，
 *       调用方需自行保证 context 仍有效（或先摘除动作）。
 */
class ActionHandler
{
public:
    ActionHandler() {}
    ActionHandler(std::nullptr_t) {}
    ActionHandler(void (*fn)(void*)) : m_fn(fn) {}
    ActionHandler(const std::function<void(void*)>& fn) : m_fn(fn) {}

    template <typename T>
    ActionHandler(void (T::*method)(void*)) : m_fn(memberInvoker(method)) {}

    template <typename T>
    ActionHandler(void (T::*method)()) : m_fn(memberInvoker(method)) {}

    ActionHandler& operator=(std::nullptr_t) { m_fn = nullptr; return *this; }
    ActionHandler& operator=(void (*fn)(void*)) { m_fn = fn; return *this; }
    ActionHandler& operator=(const std::function<void(void*)>& fn) { m_fn = fn; return *this; }

    template <typename T>
    ActionHandler& operator=(void (T::*method)(void*))
    {
        m_fn = memberInvoker(method);
        return *this;
    }

    template <typename T>
    ActionHandler& operator=(void (T::*method)())
    {
        m_fn = memberInvoker(method);
        return *this;
    }

    explicit operator bool() const { return static_cast<bool>(m_fn); }
    void operator()(void* context) const { m_fn(context); }

private:
    template <typename T>
    static std::function<void(void*)> memberInvoker(void (T::*method)(void*))
    {
        return [method](void* context) {
            T* object = static_cast<T*>(context);
            if (object) {
                (object->*method)(context);
            }
        };
    }

    template <typename T>
    static std::function<void(void*)> memberInvoker(void (T::*method)())
    {
        return [method](void* context) {
            T* object = static_cast<T*>(context);
            if (object) {
                (object->*method)();
            }
        };
    }

    std::function<void(void*)> m_fn;
};

/**
 * @brief 一个动作的描述
 *
 * handler 由 ActionHandler 统一承接普通函数、lambda/std::function 与
 * 成员函数指针；context 原样交给回调，成员函数形式下它同时是对象指针。
 * 调用方在 handler 内自行做类型转换即可。
 *
 * 动作 id 全局唯一；显示顺序(order)不在此处，由菜单/工具条的引用项决定。
 */
struct UIFRAME_EXPORT ActionDesc
{
    QString id;         ///< 唯一标识，用于查找与去重
    QString text;       ///< 显示文本
    QString iconPath;   ///< 图标资源路径，可为空
    QString shortcut;   ///< 快捷键，如 "Ctrl+R"，可为空
    ActionHandler handler; ///< 触发回调（普通函数 / lambda / 成员函数）
    void*   context;    ///< 回调上下文；成员函数形式下为对象指针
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
 * @brief 动作池：一组 QAction 的创建、持有、状态管理与销毁
 *
 * 每个区域管理器各自持有一个 ActionPool：动作由自己创建、自己销毁，
 * 不再依赖任何"全局动作仓库"，也不需要跨管理器的删除通知。
 * QAction 以构造传入的 QObject 为 parent，但所有权归本池（析构时显式销毁）。
 *
 * 需要对外复用同一个 QAction 时，用 action(id) 取只读引用即可；
 * QAction 可同时挂到多个 QMenu/QToolBar，勾选/禁用/隐藏状态天然同步。
 *
 * @note 全部接口仅允许 GUI 线程调用。
 */
class UIFRAME_EXPORT ActionPool
{
public:
    /**
     * @brief 构造动作池
     * @param parent 新建 QAction 的 QObject 父对象（通常是主界面）
     */
    explicit ActionPool(QObject* parent);

    /**
     * @brief 销毁本池创建的全部 QAction
     */
    ~ActionPool();

    /**
     * @brief 创建并纳入一个动作
     * @param desc  动作描述（id 必填且池内唯一）
     * @param owner 资源归属名（插件 json name），为空表示框架内置
     * @return 成功返回 true；id 为空或池内已存在返回 false
     */
    bool add(const ActionDesc& desc, const QString& owner = QString());

    /**
     * @brief 销毁一个动作
     * @param id 动作 id
     * @return 成功返回 true；不存在返回 false
     * @note 调用方需先摘除自己区域内对该 QAction 的引用记录
     */
    bool remove(const QString& id);

    /**
     * @brief 按 owner 批量销毁动作
     * @param owner 资源归属名
     * @return 实际销毁数量
     */
    std::size_t removeByOwner(const QString& owner);

    /**
     * @brief 查询某 owner 名下的动作 id 列表
     * @param owner 资源归属名
     * @return id 列表（按创建顺序）
     * @note 供持有者批量摘除引用记录后再 removeByOwner
     */
    QStringList idsByOwner(const QString& owner) const;

    /** @brief 判断动作是否存在 */
    bool contains(const QString& id) const;
    /** @brief 获取全部动作 id（按创建顺序） */
    QStringList ids() const;

    /**
     * @brief 获取动作描述，并同步当前 enabled/visible/checked 状态
     * @return 同步后的描述；不存在时返回空 id 的默认对象
     */
    ActionDesc desc(const QString& id) const;

    /** @brief 程序触发动作回调，不存在或已禁用返回 false */
    bool trigger(const QString& id);
    /** @brief 设置可用状态 */
    bool setEnabled(const QString& id, bool enabled);
    /** @brief 设置可见状态 */
    bool setVisible(const QString& id, bool visible);
    /** @brief 设置勾选状态（非 checkable 返回 false） */
    bool setChecked(const QString& id, bool checked);
    /** @brief 查询可用状态 */
    bool isEnabled(const QString& id) const;
    /** @brief 查询可见状态 */
    bool isVisible(const QString& id) const;
    /** @brief 查询勾选状态 */
    bool isChecked(const QString& id) const;

    /**
     * @brief 按 id 取本池创建的 QAction（对外获取接口）
     * @return 共享 QAction 指针；不存在返回 nullptr
     * @note 只读引用，禁止 delete；可挂到任意 QMenu/QToolBar 实现同动作复用
     */
    QAction* action(const QString& id) const;

private:
    Q_DISABLE_COPY(ActionPool)

    struct Item
    {
        ActionDesc desc;
        QString    owner;
        QAction*   action;
    };

    /** @brief 查找动作下标，不存在返回 -1 */
    int indexOf(const QString& id) const;

    QObject*    m_parent;
    QList<Item> m_items;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_ACTIONPOOL_H
