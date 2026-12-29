#ifndef QES_UI_STATUSBARMANAGER_H
#define QES_UI_STATUSBARMANAGER_H

#include "UiManager.h"

#include <QList>
#include <QString>

#include <cstddef>

class QWidget;

namespace QES {
namespace ui {

class AppWindow;
struct ViewFactory;

/**
 * @brief 状态栏管理器（区域 id："statusbar"）
 *
 * 临时消息与永久控件互不干扰：showMessage 走 QStatusBar 原生消息区，
 * 永久控件用 insertPermanentWidget 按 order 插入。
 */
class UIFRAME_EXPORT StatusBarManager : public UiManager
{
public:
    /**
     * @brief 构造状态栏管理器
     * @param shell 所属主界面
     */
    explicit StatusBarManager(AppWindow* shell);

    /**
     * @brief 析构状态栏管理器
     *
     * 永久控件由 QStatusBar 的父子体系销毁。
     */
    ~StatusBarManager();

    /**
     * @brief 显示临时消息
     * @param text      消息文本
     * @param timeoutMs 显示时长（毫秒），为 0 时持续显示
     */
    void showMessage(const QString& text, int timeoutMs = 0);

    /**
     * @brief 清除临时消息
     */
    void clearMessage();

    /**
     * @brief 注册一个永久控件
     * @param id      控件唯一 id
     * @param factory 视图工厂，create() 产出的 QWidget 作为控件内容
     * @param order   同区域内排序，值小者靠前
     * @param owner   资源归属名（插件 json name）
     * @return 注册成功返回 true；id 为空、id 重复、factory 为空或创建失败返回 false
     */
    bool addPermanentWidget(const QString& id,
                            ViewFactory* factory,
                            int order = 100,
                            const QString& owner = QString());

    /**
     * @brief 移除指定永久控件
     * @param id 控件 id
     * @return 移除成功返回 true；控件不存在返回 false
     */
    bool removeWidget(const QString& id);

    /**
     * @brief 按插件名批量摘除永久控件
     * @param owner 资源归属名（插件 json name）
     * @return 实际移除的控件数量
     */
    std::size_t removeWidgetsByOwner(const QString& owner);

    /**
     * @brief 查询永久控件是否已注册
     * @param id 控件 id
     * @return 已注册返回 true
     */
    bool contains(const QString& id) const;

    /**
     * @brief 回收某插件的全部永久控件
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现，内部转调 removeWidgetsByOwner
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(StatusBarManager)

    struct Item
    {
        QString  id;
        QString  owner;
        int      order;
        QWidget* widget;
    };

    /**
     * @brief 查找永久控件下标
     * @param id 控件 id
     * @return 下标；不存在返回 -1
     */
    int indexOf(const QString& id) const;

    AppWindow*      m_window;
    QList<Item> m_items;    ///< 与状态栏永久控件顺序保持一致
};

} // namespace ui
} // namespace QES

#endif // QES_UI_STATUSBARMANAGER_H
