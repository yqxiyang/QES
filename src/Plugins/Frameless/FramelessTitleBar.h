#ifndef QES_FRAMELESS_TITLEBAR_H
#define QES_FRAMELESS_TITLEBAR_H

#include <QPoint>
#include <QWidget>

class QLabel;
class QMenuBar;
class QPushButton;
class QMainWindow;

namespace QES {
namespace frameless {

/**
 * @brief 无边框标题栏（菜单栏融合，VS Code 风格）
 *
 * 布局：[菜单栏] 弹簧 [窗口标题] [最小化][最大化/还原][关闭]
 *
 * 拖拽移动与双击最大化不在这里处理鼠标事件：FramelessManager 通过
 * WM_NCHITTEST 把 hitTestCaption() 命中的区域上报为 HTCAPTION，
 * 由系统接管（免费获得 Aero Snap、双击最大化/还原）。
 */
class FramelessTitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit FramelessTitleBar(QMainWindow* window, QWidget* parent = nullptr);

    /// 把 AppWindow 原有的菜单栏嵌入标题栏（同一 QMenuBar 对象，MenuManager 无感知）
    void embedMenuBar(QMenuBar* bar);

    /// 拆出菜单栏并置空父对象（还原普通窗口时调用）
    QMenuBar* takeMenuBar();

    /// 屏幕坐标是否落在拖拽区（标题栏内，但排除菜单栏与系统按钮）
    bool hitTestCaption(const QPoint& globalPos) const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) Q_DECL_OVERRIDE;

private:
    QMainWindow* m_window;
    QMenuBar*    m_menuBar;
    QLabel*      m_title;
    QPushButton* m_minButton;
    QPushButton* m_maxButton;
    QPushButton* m_closeButton;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_TITLEBAR_H
