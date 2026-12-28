#include "TitleBar.h"
#include "TitleBarProvider.h"

#include <QDebug>
#include <QEvent>
#include <QFontMetrics>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QMenuBar>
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

/// 弹层内实际条目数量不多，行高下限 28 与标题栏按钮一致
const int kToolRowHeight = 28;

/// 默认工具目录根节点（未登录 / 免登录场景）的展示标题
const QString kDefaultToolRootTitle = QStringLiteral("游客");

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

    /// 挂载一个工具按钮作为顶层条目；insertIndex < 0 表示追加到末尾
    void addButton(QWidget* button, const QString& owner, int insertIndex = -1)
    {
        if (!button) {
            return;
        }
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setFlags(Qt::ItemIsEnabled);
        item->setToolTip(0, button->toolTip().isEmpty() ? owner : button->toolTip());
        if (insertIndex < 0 || insertIndex >= m_tree->topLevelItemCount())
            m_tree->addTopLevelItem(item);
        else
            m_tree->insertTopLevelItem(insertIndex, item);
        m_tree->setItemWidget(item, 0, button);
        button->show();
        fitToContents();
    }

    void removeButton(QWidget* button)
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

    /// 优先以权限守卫写入的 qesPermissionAllowed 判断整行显隐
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
    , m_title(new QLabel(this))
    , m_minButton(new QPushButton(this))
    , m_maxButton(new QPushButton(this))
    , m_closeButton(new QPushButton(this))
    , m_height(32)
    , m_titleGeometryPending(false)
{
    setObjectName(QStringLiteral("QESFramelessTitleBar"));
    setFixedHeight(m_height);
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

    m_leftArea->setObjectName(QStringLiteral("QESFramelessLeftArea"));
    m_centerArea->setObjectName(QStringLiteral("QESFramelessCenterArea"));
    m_rightArea->setObjectName(QStringLiteral("QESFramelessRightArea"));

    // ---- 工具目录根节点：系统自带默认（用户）根节点，其他插件可经 addToolRoot 追加 ----
    // 根节点按钮与右侧区控件同处 m_rightArea：右控件从布局左侧插入（从右向左生长），
    // 根节点按钮按 order 占据布局尾部（紧邻系统按钮）。默认根节点自带标题与 QSS 头像图标，
    // 所有 addToolWidget 挂载的工具项在 rootId 留空时默认进入本节点目录。
    // 未传自定义图标时头像完全由主题 QSS 的 qproperty-icon 提供，不在代码中绘制。
    ToolRootEntry defaultRoot;
    defaultRoot.id       = QString();
    defaultRoot.title    = kDefaultToolRootTitle;
    defaultRoot.order    = 0;
    defaultRoot.button   = new QToolButton(m_rightArea);
    defaultRoot.popup    = new ToolTreePopup(this);
    defaultRoot.button->setObjectName(QStringLiteral("QESFramelessToolTreeButton"));
    defaultRoot.button->setIconSize(QSize(16, 16));
    defaultRoot.button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    defaultRoot.button->setAutoRaise(true);
    defaultRoot.button->setFocusPolicy(Qt::NoFocus);
    defaultRoot.button->setFixedHeight(m_height - 4);
    defaultRoot.button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    defaultRoot.button->hide();
    connect(defaultRoot.button, &QToolButton::clicked,
            this, [this]() { showToolTreePopup(QString()); });
    m_toolRoots.append(defaultRoot);
    rightLayout->addWidget(defaultRoot.button);
    syncToolRoot(m_toolRoots.last());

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
        if (QWidget* button = m_toolTreeEntries.at(i).button) {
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
    // 右侧组：右侧区（含根节点按钮与右控件）/ 三个系统按钮，取最靠左的边界
    QWidget* rightParts[] = { m_rightArea,
                              m_minButton, m_maxButton, m_closeButton };
    for (int i = 0; i < 4; ++i) {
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
    // 右侧区从右向左生长：先加入的贴近标题栏右侧，后加入的往左排
    rightLayout->insertWidget(0, widget);
    registerInteractive(widget, owner);
}

int TitleBar::toolTreeInsertIndex(const ToolWidgetDesc& desc) const
{
    if (desc.insertFirst) {
        return 0;
    }
    // 只统计同一根节点目录下的条目：返回该目录内的局部下标
    // 同 order 追加到同权重末尾，保证挂载顺序稳定
    int index = 0;
    for (const ToolTreeEntry& entry : m_toolTreeEntries) {
        if (entry.rootId != desc.rootId)
            continue;
        if (entry.order > desc.order)
            return index;
        ++index;
    }
    return index;
}

int TitleBar::toolRootInsertIndex(int order) const
{
    // 默认根节点固定在首位，显式根节点在其后按 order 稳定排序
    for (int i = 1; i < m_toolRoots.size(); ++i) {
        if (m_toolRoots.at(i).order > order)
            return i;
    }
    return m_toolRoots.size();
}

TitleBar::ToolRootEntry* TitleBar::findToolRoot(const QString& rootId)
{
    for (int i = 0; i < m_toolRoots.size(); ++i) {
        if (m_toolRoots.at(i).id == rootId)
            return &m_toolRoots[i];
    }
    return nullptr;
}

void TitleBar::addToolWidget(const ToolWidgetDesc& desc)
{
    if (!desc.button) {
        return;
    }
    ToolRootEntry* root = findToolRoot(desc.rootId);
    if (!root || !root->popup || !root->button) {
        qWarning() << "TitleBar: 工具目录根节点不存在:" << desc.rootId;
        return;
    }
    // 同根节点目录内同 id 重复挂载时先摘除旧条目（按 id 幂等替换，便于插件重入）
    if (!desc.id.isEmpty()) {
        for (int i = m_toolTreeEntries.size() - 1; i >= 0; --i) {
            const ToolTreeEntry& entry = m_toolTreeEntries.at(i);
            if (entry.id == desc.id && entry.rootId == desc.rootId) {
                QWidget* old = entry.button;
                m_toolTreeEntries.removeAt(i);
                root->popup->removeButton(old);
                if (old && old != desc.button) {
                    old->deleteLater();
                }
                break;
            }
        }
    }
    if (root->button->isHidden()) {
        root->button->show();
    }
    // 计算在所属根节点目录内的局部下标，再换算为全局列表的插入位置
    const int localIndex = toolTreeInsertIndex(desc);
    int globalPos = 0;
    int seen = 0;
    for (int i = 0; i < m_toolTreeEntries.size(); ++i) {
        const bool sameRoot = (m_toolTreeEntries.at(i).rootId == desc.rootId);
        if (sameRoot && seen == localIndex) {
            globalPos = i;
            break;
        }
        if (sameRoot)
            ++seen;
        globalPos = i + 1;
    }
    root->popup->addButton(desc.button, desc.owner, localIndex);
    ToolTreeEntry newEntry;
    newEntry.button = desc.button;
    newEntry.owner  = desc.owner;
    newEntry.id     = desc.id;
    newEntry.rootId = desc.rootId;
    newEntry.order  = desc.order;
    m_toolTreeEntries.insert(globalPos, newEntry);

    // 外部提前销毁按钮时同步摘掉树节点，避免残留空行
    QWidget* button = desc.button;
    const QString rootId = desc.rootId;
    QObject::connect(button, &QObject::destroyed, this, [this, button, rootId]() {
        for (int i = m_toolTreeEntries.size() - 1; i >= 0; --i) {
            if (m_toolTreeEntries.at(i).button == button) {
                m_toolTreeEntries.removeAt(i);
                break;
            }
        }
        if (ToolRootEntry* root = findToolRoot(rootId)) {
            if (root->popup)
                root->popup->removeButton(button);
        }
    });
    scheduleTitleGeometry();
}

void TitleBar::addToolRoot(const ToolRootDesc& desc)
{
    int rootIndex = -1;
    for (int i = 0; i < m_toolRoots.size(); ++i) {
        if (m_toolRoots.at(i).id == desc.id) {
            rootIndex = i;
            break;
        }
    }
    if (rootIndex >= 0) {
        // 更新已有根节点（含默认根节点）：标题/图标直接生效
        ToolRootEntry& existing = m_toolRoots[rootIndex];
        existing.title = desc.title;
        existing.icon  = desc.icon;
        if (!desc.owner.isEmpty())
            existing.owner = desc.owner;
        if (!desc.id.isEmpty() && existing.order != desc.order) {
            // order 变化时与其它显式根节点重新按 order 稳定排序
            ToolRootEntry root = m_toolRoots.takeAt(rootIndex);
            root.order = desc.order;
            const int pos = toolRootInsertIndex(root.order);
            QHBoxLayout* rightLayout =
                    qobject_cast<QHBoxLayout*>(m_rightArea->layout());
            if (rightLayout) {
                rightLayout->removeWidget(root.button);
                // 布局前段为右控件（n 个），尾段为根节点（当前 k-1 个）：
                // n = layout->count() - m_toolRoots.size()
                const int insertAt =
                        rightLayout->count() - m_toolRoots.size() + pos;
                rightLayout->insertWidget(insertAt, root.button);
            }
            m_toolRoots.insert(pos, root);
            rootIndex = pos;
        }
        syncToolRoot(m_toolRoots[rootIndex]);
        scheduleTitleGeometry();
        return;
    }
    if (desc.id.isEmpty()) {
        return;   // 默认根节点由标题栏内置创建，只会走上面的更新分支
    }
    ToolRootEntry root;
    root.id     = desc.id;
    root.owner  = desc.owner;
    root.title  = desc.title;
    root.icon   = desc.icon;
    root.order  = desc.order;
    root.button = new QToolButton(m_rightArea);
    root.popup  = new ToolTreePopup(this);
    root.button->setObjectName(QStringLiteral("QESFramelessToolTreeButton"));
    root.button->setIconSize(QSize(16, 16));
    root.button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    root.button->setAutoRaise(true);
    root.button->setFocusPolicy(Qt::NoFocus);
    root.button->setFixedHeight(m_height - 4);
    root.button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    const QString rootId = root.id;
    connect(root.button, &QToolButton::clicked,
            this, [this, rootId]() { showToolTreePopup(rootId); });

    const int pos = toolRootInsertIndex(desc.order);
    QHBoxLayout* rightLayout = qobject_cast<QHBoxLayout*>(m_rightArea->layout());
    if (rightLayout) {
        // 布局前段为右控件（n 个），尾段为根节点（当前 m_toolRoots.size() 个）
        const int insertAt = rightLayout->count() - m_toolRoots.size() + pos;
        rightLayout->insertWidget(insertAt, root.button);
    }
    m_toolRoots.insert(pos, root);
    syncToolRoot(m_toolRoots[pos]);
    m_toolRoots[pos].button->show();
    scheduleTitleGeometry();
}

void TitleBar::removeToolRoot(const QString& rootId)
{
    if (rootId.isEmpty()) {
        return;   // 默认根节点由标题栏持有，不可移除
    }
    int rootIndex = -1;
    for (int i = 0; i < m_toolRoots.size(); ++i) {
        if (m_toolRoots.at(i).id == rootId) {
            rootIndex = i;
            break;
        }
    }
    if (rootIndex < 0) {
        return;
    }
    // 该根节点目录下的工具条目随根节点一起回收
    for (int i = m_toolTreeEntries.size() - 1; i >= 0; --i) {
        if (m_toolTreeEntries.at(i).rootId == rootId) {
            QWidget* button = m_toolTreeEntries.at(i).button;
            m_toolTreeEntries.removeAt(i);
            if (button) {
                QObject::disconnect(button, &QObject::destroyed, this, nullptr);
                button->deleteLater();
            }
        }
    }
    ToolRootEntry root = m_toolRoots.takeAt(rootIndex);
    if (root.button) {
        // 先摘出布局再延迟销毁，保证布局条目数与 m_toolRoots 同步
        if (QHBoxLayout* rightLayout =
                    qobject_cast<QHBoxLayout*>(m_rightArea->layout())) {
            rightLayout->removeWidget(root.button);
        }
        root.button->hide();
        root.button->deleteLater();
    }
    delete root.popup;
    root.popup = nullptr;
    scheduleTitleGeometry();
}

void TitleBar::syncToolRoot(ToolRootEntry& root)
{
    if (!root.button)
        return;
    // 默认根节点标题留空表示未登录 / 免登录，回退到内置默认标题
    const QString title = (root.id.isEmpty() && root.title.isEmpty())
                                  ? kDefaultToolRootTitle : root.title;
    root.button->setText(title);
    root.button->setToolTip(title.isEmpty()
                            ? QStringLiteral("工具目录") : title);
    if (!root.icon.isNull()) {
        root.button->setIcon(root.icon);
        return;
    }
    // 未指定自定义图标时沿用主题 QSS 的 qproperty-icon：
    // 清掉可能存在的代码图标并重新 polish，让当前皮肤重新注入默认图标
    root.button->setIcon(QIcon());
    if (QStyle* s = root.button->style()) {
        s->unpolish(root.button);
        s->polish(root.button);
    }
}

void TitleBar::showToolTreePopup(const QString& rootId)
{
    ToolRootEntry* root = findToolRoot(rootId);
    if (!root || !root->popup || !root->button)
        return;
    root->popup->showAnchored(root->button);
}

QPushButton* TitleBar::addToolButton(const QIcon& icon, const QString& toolTip,
                                     const QString& owner)
{
    // 工具按钮就是右侧区控件：统一走 addRightWidget，归属回收/交互判定同一套
    QPushButton* button = new QPushButton(m_rightArea);
    button->setObjectName(QStringLiteral("QESFramelessToolButton"));
    button->setFlat(true);
    button->setIcon(icon);
    button->setIconSize(QSize(16, 16));
    button->setFixedSize(28, 28);
    button->setToolTip(toolTip);
    button->setFocusPolicy(Qt::NoFocus);
    addRightWidget(button, owner);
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
    for (int i = 0; i < m_toolRoots.size(); ++i) {
        if (m_toolRoots.at(i).button)
            m_toolRoots.at(i).button->setFixedHeight(m_height - 4);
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
            QWidget* button = m_toolTreeEntries.at(i).button;
            const QString rootId = m_toolTreeEntries.at(i).rootId;
            m_toolTreeEntries.removeAt(i);
            if (ToolRootEntry* root = findToolRoot(rootId)) {
                if (root->popup)
                    root->popup->removeButton(button);
            }
            if (button)
                button->deleteLater();
        }
    }
    // 回收归属该 owner 的显式根节点（含其目录下条目）
    for (int i = m_toolRoots.size() - 1; i >= 0; --i) {
        if (!m_toolRoots.at(i).id.isEmpty() && m_toolRoots.at(i).owner == owner) {
            const QString rootId = m_toolRoots.at(i).id;
            removeToolRoot(rootId);
        }
    }
    for (int i = m_widgets.size() - 1; i >= 0; --i) {
        if (m_widgets.at(i).owner == owner) {
            QWidget* widget = m_widgets.at(i).widget;
            m_widgets.removeAt(i);
            if (QHBoxLayout* rightLayout =
                        qobject_cast<QHBoxLayout*>(m_rightArea->layout())) {
                rightLayout->removeWidget(widget);
            }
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
        scheduleTitleGeometry();
        break;
    case QEvent::StyleChange:
        scheduleTitleGeometry();
        // 换肤会重新 polish 并按 qproperty-icon 覆盖图标；自定义根节点图标在此后补回
        QTimer::singleShot(0, this, [this]() {
            for (int i = 0; i < m_toolRoots.size(); ++i) {
                const ToolRootEntry& root = m_toolRoots.at(i);
                if (root.button && !root.icon.isNull())
                    root.button->setIcon(root.icon);
            }
        });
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

    // 系统按钮图标完全由两套皮肤的 QSS qproperty-icon 提供
    // （正常态 / 最大化还原态各有图标），这里只清掉调用方可能通过
    // setSystemButtonIcon 设置的代码图标，再重新 polish 让 QSS 按当前
    // 主题与 qesMaximized 状态重新注入对应图标，不在代码里绘制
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
    if (child == m_leftArea || child == m_rightArea
        || child == m_centerArea) {
        return false;
    }

    if (child == m_menuBar || child == m_minButton
        || child == m_maxButton || child == m_closeButton) {
        return true;
    }

    for (int i = 0; i < m_toolRoots.size(); ++i) {
        QToolButton* button = m_toolRoots.at(i).button;
        if (button && (button == child || button->isAncestorOf(child)))
            return true;
    }

    for (int i = 0; i < m_widgets.size(); ++i) {
        QWidget* widget = m_widgets.at(i).widget;
        if (widget == child || widget->isAncestorOf(child)) {
            return true;
        }
    }

    // 未知子控件一律视为可交互，避免点击被当成拖动窗口
    return true;
}

} // namespace frameless
} // namespace QES
