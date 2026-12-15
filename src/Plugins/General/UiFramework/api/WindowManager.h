#ifndef QES_UI_WINDOWMANAGER_H
#define QES_UI_WINDOWMANAGER_H

#include "UiManager.h"

#include <QIcon>
#include <QRect>
#include <QSize>
#include <QString>

namespace QES {
namespace ui {

class AppWindow;

/**
 * @brief 窗口管理器（区域 id："window"）
 *
 * 只提供窗口通用控制（标题/图标/几何/显示状态），不含任何专用扩展钩子。
 * 无边框等扩展由外部插件的 UiManager 子类基于 AppWindow 的 QMainWindow
 * 公开 API 自行实现，本类不需要为此修改（开闭原则）。
 *
 * 窗口属性不属于任何 owner 资源，removeByOwner 为空实现。
 */
class UIFRAME_EXPORT WindowManager : public UiManager
{
public:
    /**
     * @brief 构造窗口管理器
     * @param shell 所属主界面，全部操作都转发给它
     */
    explicit WindowManager(AppWindow* shell);

    /**
     * @brief 析构窗口管理器
     *
     * 只解除持有关系，不销毁主界面。
     */
    ~WindowManager();

    /**
     * @brief 设置窗口标题
     * @param title 新标题文本
     */
    void setTitle(const QString& title);

    /**
     * @brief 获取窗口标题
     * @return 当前窗口标题
     */
    QString title() const;

    /**
     * @brief 设置窗口图标
     * @param icon 新图标
     */
    void setIcon(const QIcon& icon);

    /**
     * @brief 获取窗口图标
     * @return 当前窗口图标
     */
    QIcon icon() const;

    /**
     * @brief 设置窗口几何区域
     * @param geometry 目标几何（不含窗口边框）
     */
    void setGeometry(const QRect& geometry);

    /**
     * @brief 获取窗口几何区域
     * @return 当前几何（不含窗口边框）
     */
    QRect geometry() const;

    /**
     * @brief 设置窗口最小尺寸
     * @param size 最小尺寸
     */
    void setMinimumSize(const QSize& size);

    /**
     * @brief 获取窗口最小尺寸
     * @return 当前最小尺寸
     */
    QSize minimumSize() const;

    /**
     * @brief 设置窗口最大尺寸
     * @param size 最大尺寸
     */
    void setMaximumSize(const QSize& size);

    /**
     * @brief 获取窗口最大尺寸
     * @return 当前最大尺寸
     */
    QSize maximumSize() const;

    /**
     * @brief 以普通状态显示窗口
     */
    void showNormal();

    /**
     * @brief 以最小化状态显示窗口
     */
    void showMinimized();

    /**
     * @brief 以最大化状态显示窗口
     */
    void showMaximized();

    /**
     * @brief 以全屏状态显示窗口
     */
    void showFullScreen();

    /**
     * @brief 标记窗口装饰（标题栏）是否已被扩展接管（如 Frameless）
     * @param enabled 已接管传 true，还原传 false
     *
     * 接管后框架可直接全屏展示；未接管时必须保留系统标题栏，
     * 否则窗口没有最小化/最大化/关闭按钮与拖动区域。
     */
    void setCustomChrome(bool enabled);

    /**
     * @brief 查询窗口装饰是否已被扩展接管
     * @return 已被接管返回 true
     */
    bool hasCustomChrome() const;

    /**
     * @brief 回收某插件的资源
     * @param owner 资源归属名
     * @note UiManager 接口实现；窗口属性无 owner 资源，空实现
     */
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(WindowManager)

    AppWindow* m_window;
    bool m_customChrome;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_WINDOWMANAGER_H
