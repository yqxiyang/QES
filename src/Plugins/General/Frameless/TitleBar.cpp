#include "TitleBar.h"
#include "TitleBarProvider.h"

#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QScreen>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

namespace QES {
namespace frameless {

namespace {
QES::frameless::TitleBarProvider* g_titleBarProvider = nullptr;

/// 默认用户图标：Lucide user 线性描边；QSS 可用 qproperty-icon 覆盖
QIcon makeDefaultUserIcon()
{
    QPixmap pix(32, 32);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor(QStringLiteral("#B3E5FC")));
    pen.setWidthF(2.6);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    // <circle cx="12" cy="8" r="4"/>，按 32/24 放大
    p.drawEllipse(QRectF(10.67, 5.33, 10.66, 10.66));

    // <path d="M4 20a8 8 0 0 1 16 0"/>
    QRectF arcRect(5.33, 16.0, 21.34, 21.34);
    QPainterPath path;
    path.arcMoveTo(arcRect, 180);
    path.arcTo(arcRect, 180, 180);
    p.drawPath(path);
    return QIcon(pix);
}

/// 弹层内实际条目数量不多，行高下限 28 与标题栏按钮一致
const int kToolRowHeight = 28;

} // namespace

// ---------------------------------------------------------------------
// ToolTreePopup：标题栏根节点展开后的工具目录（直接列出各 addToolWidget 挂载的按钮）
// ---------------------------------------------------------------------
class ToolTreePopup : public QFrame
{
public:
    explicit ToolTreePopup(QWidget* parent = nullptr)
        : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint)
    {
        setObjectName(QStringLiteral("QESFramelessToolTreePopup"));

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(2, 2, 2, 2);
        layout->setSpacing(0);

        m_tree = new QTreeWidget(this);
        m_tree->setObjectName(QStringLiteral("QESFramelessToolTree"));
        m_tree->setHeaderHidden(true);
        m_tree->setRootIsDecorated(false);
        m_tree->setIndentation(0);
        m_tree->setSelectionMode(QAbstractItemView::NoSelection);
        m_tree->setFocusPolicy(Qt::NoFocus);
        m_tree->setFrameShape(QFrame::NoFrame);
        m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_tree->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        layout->addWidget(m_tree);
    }

    /// 挂载一个工具按钮作为顶层条目；insertFirst 时插到目录首位
    void addButton(QToolButton* button, const QString& owner,
                   bool insertFirst = false)
    {
        if (!button) {
            return;
        }
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setFlags(Qt::ItemIsEnabled);
        item->setToolTip(0, button->toolTip().isEmpty() ? owner : button->toolTip());
        if (insertFirst)
            m_tree->insertTopLevelItem(0, item);
        else
            m_tree->addTopLevelItem(item);
        m_tree->setItemWidget(item, 0, button);
        button->show();
        fitToContents();
    }

    void removeButton(QToolButton* button)
    {
        if (!button) {
            return;
        }
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            QTreeWidgetItem* item = m_tree->topLevelItem(i);
            if (m_tree->itemWidget(item, 0) == button) {
                m_tree->removeItemWidget(item, 0);
                delete item;
                fitToContents();
                return;
            }
        }
    }

    /// 同步各工具行显隐：权限守卫在控件上写 qesPermissionAllowed，
    /// 优先以它为准（QTreeWidget 隐藏行时也会把控件标成 hidden，不能反推权限）；
    /// 未绑定的控件退回 isHidden 判断。
    void syncVisibleRows()
    {
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            QTreeWidgetItem* item = m_tree->topLevelItem(i);
            QWidget* widget = m_tree->itemWidget(item, 0);
            if (!widget) {
                m_tree->setRowHidden(i, QModelIndex(), true);
                continue;
            }
            const QVariant allowedProp = widget->property("qesPermissionAllowed");
            const bool visible = allowedProp.isValid() ? allowedProp.toBool()
                                                       : !widget->isHidden();
            m_tree->setRowHidden(i, QModelIndex(), !visible);
            // 行曾被隐藏时控件也会被隐藏，恢复行后补一次显示
            if (visible && widget->isHidden())
                widget->show();
        }
    }

    /// 按条目控件实际尺寸贴合弹层，避开 QTreeWidget 默认 256x192 留下的空白
    void fitToContents()
    {
        syncVisibleRows();
        int width = 0;
        int height = 0;
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            QTreeWidgetItem* item = m_tree->topLevelItem(i);
            if (m_tree->isRowHidden(i, QModelIndex()))
                continue;
            QWidget* widget = m_tree->itemWidget(item, 0);
            const QSize s = widget ? widget->sizeHint() : item->sizeHint(0);
            width = qMax(width, s.width());
            height += qMax(s.height(), kToolRowHeight) + 2;
        }
        const int contentWidth  = qMax(40, width + 4);
        const int contentHeight = qMin(320, qMax(32, height + 4));
        m_tree->setColumnWidth(0, contentWidth - 2);
        m_tree->setFixedSize(contentWidth, contentHeight);
        setFixedSize(contentWidth + 4, contentHeight + 4);
    }

    void showAnchored(QToolButton* anchor)
    {
        if (!anchor) {
            return;
        }
        fitToContents();
        QPoint pos = anchor->mapToGlobal(QPoint(anchor->width() - width(),
                                                anchor->height() + 2));
        if (QScreen* screen = QGuiApplication::primaryScreen()) {
            const QRect avail = screen->availableGeometry();
            if (pos.x() < avail.left())
                pos.setX(avail.left());
            if (pos.x() + width() > avail.right())
                pos.setX(avail.right() - width());
            if (pos.y() + height() > avail.bottom())
                pos.setY(anchor->mapToGlobal(QPoint(0, 0)).y() - height() - 2);
        }
        move(pos);
        show();
        raise();
    }

private:
    QTreeWidget* m_tree;
};

TitleBarProvider::~TitleBarProvider()
{
}

TitleBarProvider* TitleBarProvider::instance()
{
    return g_titleBarProvider;
}

void TitleBarProvider::setInstance(TitleBarProvider* provider)
{
    g_titleBarProvider = provider;
}

TitleBar::TitleBar(QWidget* window, QWidget* parent)
    : QWidget(parent)
    , m_window(window)
    , m_menuBar(nullptr)
    , m_leftArea(new QWidget(this))
    , m_centerArea(new QWidget(this))
    , m_rightArea(new QWidget(this))
    , m_toolArea(new QWidget(this))
    , m_toolTreeButton(new QToolButton(this))
    , m_toolTreePopup(new ToolTreePopup(this))
    , m_title(new QLabel(this))
    , m_minButton(new QPushButton(this))
    , m_maxButton(new QPushButton(this))
    , m_closeButton(new QPushButton(this))
    , m_height(32)
    , m_titleGeometryPending(false)
{
    setObjectName(QStringLiteral("QESFramelessTitleBar"));
    setFixedHeight(m_height);
    m_toolTreeButton->hide();
    // ---- 三段区域 ----
    QHBoxLayout* leftLayout = new QHBoxLayout(m_leftArea);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    QHBoxLayout* centerLayout = new QHBoxLayout(m_centerArea);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(0);

    QHBoxLayout* rightLayout = new QHBoxLayout(m_rightArea);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);

    QHBoxLayout* toolLayout = new QHBoxLayout(m_toolArea);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(4);

    m_leftArea->setObjectName(QStringLiteral("QESFramelessLeftArea"));
    m_centerArea->setObjectName(QStringLiteral("QESFramelessCenterArea"));
    m_rightArea->setObjectName(QStringLiteral("QESFramelessRightArea"));
    m_toolArea->setObjectName(QStringLiteral("QESFramelessToolArea"));

    // ---- 工具目录根节点：默认用户图标（可由 QSS 的 qproperty-icon 替换） ----
    m_toolTreeButton->setObjectName(QStringLiteral("QESFramelessToolTreeButton"));
    m_toolTreeButton->setIcon(makeDefaultUserIcon());
    m_toolTreeButton->setIconSize(QSize(16, 16));
    m_toolTreeButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_toolTreeButton->setAutoRaise(true);
    m_toolTreeButton->setFocusPolicy(Qt::NoFocus);
    m_toolTreeButton->setFixedHeight(m_height - 4);
    m_toolTreeButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(m_toolTreeButton, &QToolButton::clicked,
            this, &TitleBar::showToolTreePopup);
    syncToolTreeRoot();

    // ---- 标题 ----
    // 标题脱离布局流：以标题栏自身的中点绝对居中，左右分区再加多少控件都不会挤占它。
    // 由 updateTitleGeometry() 把 QLabel 限制在不与左右控件重叠的安全矩形内。
    m_title->setObjectName(QStringLiteral("QESFramelessTitle"));
    m_titleText = window ? window->windowTitle() : QString();
    m_title->setText(m_titleText);
    m_title->setAlignment(Qt::AlignCenter);
    // 标题只是视觉覆盖层：鼠标穿透，标题区仍可作为拖拽区，也不遮挡中心区控件
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    // ---- 系统按钮 ----
    m_minButton->setObjectName(QStringLiteral("QESFramelessMinButton"));
    m_maxButton->setObjectName(QStringLiteral("QESFramelessMaxButton"));
    m_closeButton->setObjectName(QStringLiteral("QESFramelessCloseButton"));
    // 图标统一由 QSS 的 qproperty-icon 注入，这里只做尺寸与行为初始化
    QPushButton* buttons[3] = { m_minButton, m_maxButton, m_closeButton };
    for (int i = 0; i < 3; ++i) {
        buttons[i]->setFlat(true);
        buttons[i]->setFixedSize(40, m_height - 4);
        buttons[i]->setIconSize(QSize(16, 16));
        buttons[i]->setFocusPolicy(Qt::NoFocus);
    }
    // 初始化最大化状态属性，供 QSS 选择 max / restore 图标
    applyStandardIcon(Maximize);
    setSystemButtonToolTip(Minimize, QStringLiteral("最小化"));
    setSystemButtonToolTip(Maximize, QStringLiteral("最大化 / 还原"));
    setSystemButtonToolTip(Close, QStringLiteral("关闭"));

    // ---- 主布局 ----
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 0, 2, 0);
    layout->setSpacing(4);
    layout->addWidget(m_leftArea, 0);
    layout->addWidget(m_centerArea, 1);
    layout->addWidget(m_rightArea, 0);
    layout->addWidget(m_toolArea, 0);
    layout->addWidget(m_toolTreeButton, 0);
    layout->addWidget(m_minButton);
    layout->addWidget(m_maxButton);
    layout->addWidget(m_closeButton);

    m_title->raise();
    scheduleTitleGeometry();

    if (m_window) {
        connect(m_minButton, &QPushButton::clicked, m_window, &QWidget::showMinimized);
        connect(m_closeButton, &QPushButton::clicked, m_window, &QWidget::close);
        connect(m_maxButton, &QPushButton::clicked, m_window, [this]() {
            if (m_window->isMaximized()) {
                m_window->showNormal();
            } else {
                m_window->showMaximized();
            }
        });

        // 窗口标题/最大化状态变化时同步标题栏
        m_window->installEventFilter(this);
    }
}

TitleBar::~TitleBar()
{
    // 先摘掉子控件 destroyed 监听：避免弹层析构删除宿主控件时回调已析构的 TitleBar
    for (int i = 0; i < m_toolTreeEntries.size(); ++i) {
        if (QToolButton* button = m_toolTreeEntries.at(i).button) {
            QObject::disconnect(button, &QObject::destroyed, this, nullptr);
        }
    }
    m_toolTreeEntries.clear();
}

// ---------------- 标题 ----------------

void TitleBar::setTitleText(const QString& text)
{
    m_titleText = text;
    updateTitleGeometry();
}

QString TitleBar::titleText() const
{
    return m_titleText;
}

void TitleBar::setTitleAlignment(Qt::Alignment alignment)
{
    // 对齐只在「居中的安全矩形」内部生效，不会把标题推出中心区域
    m_title->setAlignment(alignment);
    updateTitleGeometry();
}

// ---------------- 标题几何 ----------------

void TitleBar::scheduleTitleGeometry()
{
    if (m_titleGeometryPending) {
        return;
    }
    m_titleGeometryPending = true;
    QTimer::singleShot(0, this, [this]() {
        m_titleGeometryPending = false;
        updateTitleGeometry();
    });
}

void TitleBar::updateTitleGeometry()
{
    if (!m_title) {
        return;
    }
    // 保证读到的是本轮布局计算后的子控件 geometry
    if (QLayout* l = layout()) {
        l->activate();
    }

    const int center = width() / 2;
    int leftBoundary = 0;
    int rightBoundary = width();

    // 左侧组（菜单栏嵌在 leftArea 内，故取它的右边界即可）
    if (m_leftArea && m_leftArea->isVisible() && m_leftArea->width() > 0) {
        leftBoundary = qMax(leftBoundary, m_leftArea->geometry().right() + 1);
    }
    // 右侧组：右分区 / 工具区 / 三个系统按钮，取最靠左的边界
    QWidget* rightParts[] = { m_rightArea, m_toolArea, m_toolTreeButton,
                              m_minButton, m_maxButton, m_closeButton };
    for (int i = 0; i < 6; ++i) {
        QWidget* w = rightParts[i];
        if (w && w->isVisible() && w->width() > 0) {
            rightBoundary = qMin(rightBoundary, w->geometry().left());
        }
    }

    // 以中点为中心取左右等量可用空间，保证标题永远落在标题栏正中
    const int gap = 4;
    int half = qMin(center - leftBoundary, rightBoundary - center) - gap;
    if (half < 0) {
        half = 0;
    }
    const int available = half * 2;

    QFontMetrics fm(m_title->font());
    const QString shown = fm.elidedText(m_titleText, Qt::ElideRight, available);
    if (m_title->text() != shown) {
        m_title->setText(shown);
    }
    m_title->setGeometry(center - available / 2, 0, available, height());
}

// ---------------- 分区 ----------------

QWidget* TitleBar::leftArea() const
{
    return m_leftArea;
}

QWidget* TitleBar::centerArea() const
{
    return m_centerArea;
}

QWidget* TitleBar::rightArea() const
{
    return m_rightArea;
}

void TitleBar::addLeftWidget(QWidget* widget, const QString& owner)
{
    if (!widget) {
        return;
    }
    m_leftArea->layout()->addWidget(widget);
    registerInteractive(widget, owner);
}

void TitleBar::addRightWidget(QWidget* widget, const QString& owner)
{
    if (!widget) {
        return;
    }
    QHBoxLayout* rightLayout = qobject_cast<QHBoxLayout*>(m_rightArea->layout());
    if (!rightLayout) {
        return;
    }
    // 右侧区从右向左生长：先加入的贴近工具按钮，后加入的往左排
    rightLayout->insertWidget(0, widget);
    registerInteractive(widget, owner);
}

void TitleBar::addToolWidget(QToolButton* button, const QString& owner,
                             bool insertFirst)
{
    if (!button || !m_toolTreePopup) {
        return;
    }
    if(m_toolTreeButton->isHidden())
    {
        m_toolTreeButton->show();
    }
    if (insertFirst)
        m_toolTreeEntries.insert(0, { button, owner });
    else
        m_toolTreeEntries.append({ button, owner });
    m_toolTreePopup->addButton(button, owner, insertFirst);

    // 外部提前销毁按钮时同步摘掉树节点，避免残留空行
    QObject::connect(button, &QObject::destroyed, this, [this, button]() {
        for (int i = m_toolTreeEntries.size() - 1; i >= 0; --i) {
            if (m_toolTreeEntries.at(i).button == button) {
                m_toolTreeEntries.removeAt(i);
                break;
            }
        }
        m_toolTreePopup->removeButton(button);
    });
    scheduleTitleGeometry();
}

void TitleBar::setToolTreeRootName(const QString& name)
{
    m_rootName = name;
    syncToolTreeRoot();
    scheduleTitleGeometry();
}

void TitleBar::syncToolTreeRoot()
{
    m_toolTreeButton->setText(m_rootName);
    m_toolTreeButton->setToolTip(m_rootName.isEmpty()
                                 ? QStringLiteral("工具目录") : m_rootName);
}

void TitleBar::showToolTreePopup()
{
    m_toolTreePopup->showAnchored(m_toolTreeButton);
}

QPushButton* TitleBar::addToolButton(const QIcon& icon, const QString& toolTip,
                                     const QString& owner)
{
    QPushButton* button = new QPushButton(m_toolArea);
    button->setObjectName(QStringLiteral("QESFramelessToolButton"));
    button->setFlat(true);
    button->setIcon(icon);
    button->setIconSize(QSize(16, 16));
    button->setFixedSize(28, 28);
    button->setToolTip(toolTip);
    button->setFocusPolicy(Qt::NoFocus);
    m_toolArea->layout()->addWidget(button);

    Entry entry;
    entry.widget = button;
    entry.owner = owner;
    m_toolButtons.append(entry);
    return button;
}

// ---------------- 系统按钮 ----------------

QPushButton* TitleBar::systemButton(SystemButton which) const
{
    switch (which) {
    case Minimize: return m_minButton;
    case Maximize: return m_maxButton;
    case Close:    return m_closeButton;
    }
    return nullptr;
}

void TitleBar::setSystemButtonVisible(SystemButton which, bool visible)
{
    QPushButton* button = systemButton(which);
    if (button) {
        button->setVisible(visible);
    }
}

void TitleBar::setSystemButtonIcon(SystemButton which, const QIcon& icon)
{
    QPushButton* button = systemButton(which);
    if (!button) {
        return;
    }
    if (icon.isNull()) {
        applyStandardIcon(which);
    } else {
        button->setIcon(icon);
    }
}

void TitleBar::setSystemButtonToolTip(SystemButton which, const QString& text)
{
    QPushButton* button = systemButton(which);
    if (button) {
        button->setToolTip(text);
    }
}

// ---------------- 外观 ----------------

void TitleBar::setTitleBarHeight(int height)
{
    if (height <= 0) {
        return;
    }
    m_height = height;
    setFixedHeight(m_height);
    if (m_toolTreeButton) {
        m_toolTreeButton->setFixedHeight(m_height - 4);
    }
    QPushButton* buttons[3] = { m_minButton, m_maxButton, m_closeButton };
    for (int i = 0; i < 3; ++i) {
        buttons[i]->setFixedSize(40, m_height - 4);
    }
}

int TitleBar::titleBarHeight() const
{
    return m_height;
}

// ---------------- 菜单栏融合 ----------------

void TitleBar::embedMenuBar(QMenuBar* bar)
{
    if (!bar || m_menuBar) {
        return;
    }
    m_menuBar = bar;

    // 菜单栏插入左侧区最前面，与自定义控件同排
    bar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    QHBoxLayout* leftLayout = qobject_cast<QHBoxLayout*>(m_leftArea->layout());
    leftLayout->insertWidget(0, bar, 0);
    bar->show();
}

QMenuBar* TitleBar::takeMenuBar()
{
    if (!m_menuBar) {
        return nullptr;
    }
    QHBoxLayout* leftLayout = qobject_cast<QHBoxLayout*>(m_leftArea->layout());
    leftLayout->removeWidget(m_menuBar);
    m_menuBar->setParent(nullptr);
    QMenuBar* bar = m_menuBar;
    m_menuBar = nullptr;
    return bar;
}

// ---------------- 其它 ----------------

bool TitleBar::hitTestCaption(const QPoint& globalPos) const
{
    if (!isVisible()) {
        return false;
    }
    const QPoint localPos = mapFromGlobal(globalPos);
    if (!rect().contains(localPos)) {
        return false;
    }
    return !isInteractive(localPos);
}

void TitleBar::removeByOwner(const QString& owner)
{
    if (owner.isEmpty()) {
        return;
    }

    for (int i = m_toolTreeEntries.size() - 1; i >= 0; --i) {
        if (m_toolTreeEntries.at(i).owner == owner) {
            QToolButton* button = m_toolTreeEntries.at(i).button;
            m_toolTreeEntries.removeAt(i);
            m_toolTreePopup->removeButton(button);
            button->deleteLater();
        }
    }
    for (int i = m_widgets.size() - 1; i >= 0; --i) {
        if (m_widgets.at(i).owner == owner) {
            QWidget* widget = m_widgets.at(i).widget;
            m_widgets.removeAt(i);
            widget->deleteLater();
        }
    }
    for (int i = m_toolButtons.size() - 1; i >= 0; --i) {
        if (m_toolButtons.at(i).owner == owner) {
            QWidget* widget = m_toolButtons.at(i).widget;
            m_toolButtons.removeAt(i);
            widget->deleteLater();
        }
    }
}

bool TitleBar::event(QEvent* event)
{
    switch (event->type()) {
    case QEvent::Resize:
    case QEvent::LayoutRequest:
    case QEvent::Show:
    case QEvent::FontChange:
    case QEvent::StyleChange:
        scheduleTitleGeometry();
        break;
    default:
        break;
    }
    return QWidget::event(event);
}

bool TitleBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window) {
        if (event->type() == QEvent::WindowTitleChange) {
            setTitleText(m_window->windowTitle());
        } else if (event->type() == QEvent::WindowStateChange) {
            // 最大化/还原切换时更新图标
            applyStandardIcon(Maximize);
        }
    }
    return QWidget::eventFilter(watched, event);
}

void TitleBar::registerInteractive(QWidget* widget, const QString& owner)
{
    Entry entry;
    entry.widget = widget;
    entry.owner = owner;
    m_widgets.append(entry);
}

void TitleBar::applyStandardIcon(SystemButton which)
{
    QPushButton* button = systemButton(which);
    if (!button) {
        return;
    }

    if (which == Maximize) {
        const bool maximized = m_window
                               && (m_window->isMaximized() || m_window->isFullScreen());
        if (button->property("qesMaximized").toBool() != maximized) {
            button->setProperty("qesMaximized", maximized);
        }
    }

    // 清掉可能由 setSystemButtonIcon 设置的代码图标，重新 polish 让 QSS 的
    // qproperty-icon 按当前主题 / 当前窗口状态重新注入
    button->setIcon(QIcon());
    if (QStyle* s = button->style()) {
        s->unpolish(button);
        s->polish(button);
    }
}

bool TitleBar::isInteractive(const QPoint& localPos) const
{
    QWidget* child = childAt(localPos);
    if (!child || child == this || child == m_title) {
        return false;
    }

    // 空白容器本身被命中时仍算拖拽区，便于从空白处拖动窗口
    if (child == m_leftArea || child == m_rightArea || child == m_toolArea
        || child == m_centerArea) {
        return false;
    }

    if (child == m_menuBar || child == m_toolTreeButton
        || child == m_minButton || child == m_maxButton || child == m_closeButton) {
        return true;
    }

    for (int i = 0; i < m_widgets.size(); ++i) {
        QWidget* widget = m_widgets.at(i).widget;
        if (widget == child || widget->isAncestorOf(child)) {
            return true;
        }
    }
    for (int i = 0; i < m_toolButtons.size(); ++i) {
        QWidget* widget = m_toolButtons.at(i).widget;
        if (widget == child || widget->isAncestorOf(child)) {
            return true;
        }
    }

    // 未知子控件一律视为可交互，避免点击被当成拖动窗口
    return true;
}

} // namespace frameless
} // namespace QES
