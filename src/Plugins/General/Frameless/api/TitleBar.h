#ifndef QES_FRAMELESS_TITLEBAR_H
#define QES_FRAMELESS_TITLEBAR_H

#include "Frameless_global.h"

#include <QIcon>
#include <QList>
#include <QString>
#include <QWidget>

class QMenuBar;
class QPushButton;
class QToolButton;
class QLabel;
class QTreeWidget;
class QTreeWidgetItem;

namespace QES {
namespace frameless {

class ToolTreePopup;

/**
 * @brief 无边框标题栏（可扩展分区）
 *
 * 布局（从左到右）：
 *   [菜单栏][左侧区]   [中心区：标题]   [右侧区][工具按钮区][工具目录根节点][最小化][最大化][关闭]
 *
 * 左侧区、右侧区、工具按钮区都对外开放；工具目录由 addToolWidget() 挂载，
 * 控件所有权在加入后移交标题栏。
 * 拖拽移动与双击最大化仍由 FramelessManager 通过 WM_NCHITTEST 上报
 * HTCAPTION 交给系统处理（免费获得 Aero Snap），因此新增的可交互控件
 * 会自动排除在拖拽区之外。
 */
class FRAMELESS_EXPORT TitleBar : public QWidget
{
    Q_OBJECT

public:
    /// 系统按钮标识
    enum SystemButton
    {
        Minimize = 0, ///< 最小化
        Maximize = 1, ///< 最大化 / 还原
        Close    = 2  ///< 关闭
    };

    /**
     * @brief 构造标题栏
     * @param window 被装饰的顶层窗口（QMainWindow / QWidget / QDialog 均可），
     *               可为空（仅作为普通控件使用）
     * @param parent 父对象
     */
    explicit TitleBar(QWidget* window, QWidget* parent = nullptr);

    virtual ~TitleBar() Q_DECL_OVERRIDE;

    // ---------------- 标题 ----------------

    /// 设置标题文本
    void setTitleText(const QString& text);

    /// 当前标题文本
    QString titleText() const;

    /// 标题对齐方式，默认居中
    void setTitleAlignment(Qt::Alignment alignment);

    // ---------------- 分区 ----------------

    /// 左侧区容器（菜单栏右侧）
    QWidget* leftArea() const;

    /// 中心区容器（标题所在）
    QWidget* centerArea() const;

    /// 右侧区容器（工具按钮左侧）
    QWidget* rightArea() const;

    /**
     * @brief 往左侧区追加控件
     * @param widget 控件，加入后所有权移交标题栏
     * @param owner  资源归属名（插件 json name），用于 removeByOwner 回收
     */
    void addLeftWidget(QWidget* widget, const QString& owner = QString());

    /**
     * @brief 往右侧区追加控件
     * @param widget 控件，加入后所有权移交标题栏
     * @param owner  资源归属名（插件 json name），用于 removeByOwner 回收
     */
    void addRightWidget(QWidget* widget, const QString& owner = QString());

    /**
     * @brief 往工具目录的树形列表中挂载一个工具按钮
     * @param button      按钮，加入后所有权移交标题栏；不再直接平铺到标题栏
     * @param owner       资源归属名，用于 removeByOwner 回收
     * @param insertFirst 为 true 时插到目录首位，默认按调用顺序追加到末尾
     *
     * 标题栏右侧只显示一个根节点按钮（图标 + 用户名，图标可用 QSS 的
     * qproperty-icon 替换，默认用户图标）；点击弹出树形目录，各插件挂载的
     * 按钮按调用顺序（或 insertFirst）列为树节点，按钮自身的图标/文字/弹窗行为保持不变。
     */
    void addToolWidget(QToolButton* button, const QString& owner = QString(),
                       bool insertFirst = false);

    /**
     * @brief 设置树形根节点的显示名（通常是当前登录用户名）
     * @param name 为空时标题栏根节点只显示图标、不显示用户名
     */
    void setToolTreeRootName(const QString& name);

    /**
     * @brief 添加一个工具按钮（截图中那排图标按钮）
     * @param icon   按钮图标
     * @param toolTip 悬停提示
     * @param owner  资源归属名
     * @return 新建按钮；调用方需要连接 clicked 信号
     */
    QPushButton* addToolButton(const QIcon& icon, const QString& toolTip,
                               const QString& owner = QString());

    // ---------------- 系统按钮 ----------------

    /// 取系统按钮，非法下标返回 nullptr
    QPushButton* systemButton(SystemButton which) const;

    /// 显示/隐藏系统按钮
    void setSystemButtonVisible(SystemButton which, bool visible);

    /// 替换系统按钮图标（传空图标恢复标准图标）
    void setSystemButtonIcon(SystemButton which, const QIcon& icon);

    /// 设置系统按钮提示文本
    void setSystemButtonToolTip(SystemButton which, const QString& text);

    // ---------------- 外观 ----------------

    /// 标题栏高度，默认 32
    void setTitleBarHeight(int height);
    int titleBarHeight() const;

    // ---------------- 菜单栏融合 ----------------

    /// 把 AppWindow 原有菜单栏嵌入左侧区（同一 QMenuBar 对象，MenuManager 无感知）
    void embedMenuBar(QMenuBar* bar);

    /// 拆出菜单栏并置空父对象（还原普通窗口时调用）
    QMenuBar* takeMenuBar();

    // ---------------- 其它 ----------------

    /**
     * @brief 全局坐标是否落在拖拽区
     * @param globalPos 屏幕坐标
     * @return true 表示该点应交给系统作为标题栏拖动区
     */
    bool hitTestCaption(const QPoint& globalPos) const;

    /// 回收某个 owner 添加的全部控件
    void removeByOwner(const QString& owner);

protected:
    bool event(QEvent* event) Q_DECL_OVERRIDE;
    bool eventFilter(QObject* watched, QEvent* event) Q_DECL_OVERRIDE;

private:
    struct Entry
    {
        QWidget* widget;
        QString  owner;
    };

    struct ToolTreeEntry
    {
        QToolButton* button;
        QString      owner;
    };

    /// 布局/尺寸变化后排队一次几何更新，避免在布局计算过程中读旧 geometry
    void scheduleTitleGeometry();
    /// 把标题放到「以标题栏水平中点为中心、不与左右控件重叠」的安全矩形内
    void updateTitleGeometry();
    void registerInteractive(QWidget* widget, const QString& owner);
    void showToolTreePopup();
    void syncToolTreeRoot();
    void applyStandardIcon(SystemButton which);
    bool isInteractive(const QPoint& localPos) const;

    QWidget*      m_window;
    QMenuBar*     m_menuBar;

    QWidget*      m_leftArea;
    QWidget*      m_centerArea;
    QWidget*      m_rightArea;
    QWidget*      m_toolArea;
    QToolButton*  m_toolTreeButton;
    ToolTreePopup* m_toolTreePopup;
    QLabel*       m_title;
    QPushButton*  m_minButton;
    QPushButton*  m_maxButton;
    QPushButton*  m_closeButton;

    QList<Entry>        m_widgets;       ///< 按 owner 归属记录的外部控件
    QList<Entry>        m_toolButtons;   ///< 工具按钮（同样按 owner 记录）
    QList<ToolTreeEntry> m_toolTreeEntries; ///< 树形目录下的工具按钮（按挂载顺序）
    int           m_height;
    QString       m_titleText;     ///< 原始标题文本（用于按可用宽度省略）
    QString       m_rootName;      ///< 树形根节点显示名（用户名，权限禁用时为空）
    bool          m_titleGeometryPending;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_TITLEBAR_H
