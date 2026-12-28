#ifndef QES_FRAMELESS_TITLEBAR_H
#define QES_FRAMELESS_TITLEBAR_H

#include "Frameless_global.h"

#include <QIcon>
#include <QList>
#include <QString>
#include <QWidget>

class QMenuBar;
class QPushButton;
class QWidget;
class QLabel;
class QTreeWidget;
class QTreeWidgetItem;
class QToolButton;

namespace QES {
namespace frameless {

class ToolTreePopup;

/**
 * @brief 工具目录条目描述（插件化扩展点）
 *
 * 与 QES::settings::SettingsPageDesc 同构：任何插件只需填写描述并调用
 * TitleBar::addToolWidget(desc) 即可挂载工具按钮，无需修改标题栏代码。
 * 新增排序/位置需求时扩展本结构，不改动 addToolWidget 的调用约定。
 */
struct FRAMELESS_EXPORT ToolWidgetDesc
{
    QWidget*      button       = nullptr; ///< 工具控件，加入后所有权移交标题栏
    QString      owner;                  ///< 归属插件名，供 removeByOwner 回收
    QString      id;                     ///< 可选唯一 id；非空时同 id 重复挂载会替换旧条目
    QString      rootId;                 ///< 所属工具目录根节点 id；空 = 默认根节点
    int          order        = 100;     ///< 排序权重，小者在前；同权重按挂载顺序
    bool         insertFirst  = false;   ///< 为 true 时置顶，优先于 order
};

/**
 * @brief 工具目录根节点描述（可扩展多个根节点）
 *
 * 标题栏上的每个根节点是一个「图标 + 标题」按钮，点击弹出各自的工具目录。
 * 默认根节点（id 为空）由 Frameless 内置创建并自带内容（QSS 头像图标，
 * 默认标题「游客」，title 留空时回退到该默认标题）；所有 addToolWidget 挂载且
 * rootId 留空的工具项默认进入该节点目录。插件可在登录后传入非空 title 更新
 * 默认根节点标题（如用户名），登出再传空恢复默认；也可传非空 id 追加自己的根节点。
 */
struct FRAMELESS_EXPORT ToolRootDesc
{
    QString       id;                 ///< 根节点唯一 id；空 = 默认（用户）根节点
    QString       title;              ///< 根节点标题
    QIcon         icon;               ///< 根节点图标；空时用主题 QSS 的 qproperty-icon
    QString       owner;              ///< 归属插件名，供 removeByOwner 回收；默认根节点忽略
    int           order           = 100; ///< 排序权重，小者在前；同权重按注册顺序
};

/**
 * @brief 无边框标题栏（可扩展分区）
 *
 * 布局（从左到右）：
 *   [菜单栏][左侧区]   [中心区：标题]   [右侧区：右控件 + 工具目录根节点][最小化][最大化][关闭]
 *
 * 左侧区、右侧区对外开放，addToolButton() 创建的按钮与 addRightWidget()
 * 挂载的控件位于同一个右侧区；工具目录根节点（默认用户根节点由标题栏内置）
 * 也位于同一右侧区的最右端，工具目录条目由 addToolWidget() 挂载，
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

    /// 右侧区容器（右控件与工具目录根节点共用）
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
     * @brief 通过描述结构挂载工具控件（唯一挂载入口）
     * @param desc 条目描述，见 ToolWidgetDesc；可重复调用挂载多个控件
     *
     * 控件按 desc.rootId 挂到对应根节点的工具目录（空 = 默认根节点），
     * 在所属目录内按 order / insertFirst 排序；控件自身的图标/文字/弹窗行为保持不变。
     */
    void addToolWidget(const ToolWidgetDesc& desc);

    /**
     * @brief 注册或更新一个工具目录根节点（图标 + 标题）
     * @param desc 根节点描述，见 ToolRootDesc
     *
     * 根节点的唯一入口：id 已存在时更新标题/图标/归属与排序，不重复创建按钮；
     * id 为空表示默认（用户）根节点，由标题栏内置创建，只更新其标题/图标。
     * 显式根节点随所属 owner 卸载自动回收（removeByOwner）。
     */
    void addToolRoot(const ToolRootDesc& desc);

    /**
     * @brief 往右侧区添加一个工具按钮（与 addRightWidget 同一个区域）
     * @param icon   按钮图标
     * @param toolTip 悬停提示
     * @param owner  资源归属名，用于 removeByOwner 回收
     * @return 新建按钮；调用方需要连接 clicked 信号
     */
    QPushButton* addToolButton(const QIcon& icon, const QString& toolTip,
                               const QString& owner = QString());

    // ---------------- 系统按钮 ----------------

    /// 取系统按钮，非法下标返回 nullptr
    QPushButton* systemButton(SystemButton which) const;

    /// 显示/隐藏系统按钮
    void setSystemButtonVisible(SystemButton which, bool visible);

    /// 替换系统按钮图标（传空图标恢复当前皮肤 QSS 提供的图标）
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
        QWidget*      button;
        QString      owner;
        QString      id;
        QString      rootId;
        int          order;
    };

    struct ToolRootEntry
    {
        QString        id;      ///< 空 = 默认根节点
        QString        owner;
        QString        title;
        QIcon          icon;
        int            order;
        QToolButton*   button;
        ToolTreePopup* popup;
    };

    /// 计算新条目在所属根节点目录中的插入下标
    int toolTreeInsertIndex(const ToolWidgetDesc& desc) const;
    /// 按 id 查找根节点；空 id 返回默认根节点
    ToolRootEntry* findToolRoot(const QString& rootId);
    /// 回收一个显式根节点及其目录下全部条目（默认根节点不可移除）
    void removeToolRoot(const QString& rootId);
    /// 同步单个根节点按钮的标题/图标
    void syncToolRoot(ToolRootEntry& root);
    /// 计算显式根节点在 m_toolRoots / 根节点布局中的插入下标
    int toolRootInsertIndex(int order) const;
    /// 布局/尺寸变化后排队一次几何更新，避免在布局计算过程中读旧 geometry
    void scheduleTitleGeometry();
    /// 把标题放到「以标题栏水平中点为中心、不与左右控件重叠」的安全矩形内
    void updateTitleGeometry();
    void registerInteractive(QWidget* widget, const QString& owner);
    void showToolTreePopup(const QString& rootId);
    void applyStandardIcon(SystemButton which);
    bool isInteractive(const QPoint& localPos) const;

    QWidget*      m_window;
    QMenuBar*     m_menuBar;

    QWidget*      m_leftArea;
    QWidget*      m_centerArea;
    QWidget*      m_rightArea;      ///< 右侧区（右控件 + 工具目录根节点共用）
    QLabel*       m_title;
    QPushButton*  m_minButton;
    QPushButton*  m_maxButton;
    QPushButton*  m_closeButton;

    QList<Entry>        m_widgets;       ///< 按 owner 归属记录的右侧区控件（含工具按钮）
    QList<ToolTreeEntry> m_toolTreeEntries; ///< 各根节点目录下的工具控件
    QList<ToolRootEntry> m_toolRoots;       ///< 工具目录根节点（第 0 个为默认根节点）
    int           m_height;
    QString       m_titleText;     ///< 原始标题文本（用于按可用宽度省略）
    bool          m_titleGeometryPending;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_TITLEBAR_H
