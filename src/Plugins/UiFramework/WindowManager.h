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
    explicit WindowManager(AppWindow* shell);
    ~WindowManager();

    void setTitle(const QString& title);
    QString title() const;

    void setIcon(const QIcon& icon);
    QIcon icon() const;

    void setGeometry(const QRect& geometry);
    QRect geometry() const;

    void setMinimumSize(const QSize& size);
    QSize minimumSize() const;

    void setMaximumSize(const QSize& size);
    QSize maximumSize() const;

    void showNormal();
    void showMinimized();
    void showMaximized();
    void showFullScreen();

    /// UiManager：窗口属性无 owner 资源
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(WindowManager)

    AppWindow* m_window;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_WINDOWMANAGER_H
