#include "TitleBar.h"
#include "TitleBarProvider.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMenuBar>
#include <QPushButton>
#include <QStyle>

namespace QES {
namespace frameless {

namespace {
QES::frameless::TitleBarProvider* g_titleBarProvider = nullptr;
}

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

TitleBar::TitleBar(QMainWindow* window, QWidget* parent)
    : QWidget(parent)
    , m_window(window)
    , m_menuBar(nullptr)
    , m_leftArea(new QWidget(this))
    , m_centerArea(new QWidget(this))
    , m_rightArea(new QWidget(this))
    , m_toolArea(new QWidget(this))
    , m_title(new QLabel(m_centerArea))
    , m_minButton(new QPushButton(this))
    , m_maxButton(new QPushButton(this))
    , m_closeButton(new QPushButton(this))
    , m_height(32)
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

    QHBoxLayout* toolLayout = new QHBoxLayout(m_toolArea);
    toolLayout->setContentsMargins(0, 0, 0, 0);
    toolLayout->setSpacing(4);

    m_leftArea->setObjectName(QStringLiteral("QESFramelessLeftArea"));
    m_centerArea->setObjectName(QStringLiteral("QESFramelessCenterArea"));
    m_rightArea->setObjectName(QStringLiteral("QESFramelessRightArea"));
    m_toolArea->setObjectName(QStringLiteral("QESFramelessToolArea"));

    // ---- 标题 ----
    m_title->setObjectName(QStringLiteral("QESFramelessTitle"));
    m_title->setText(window ? window->windowTitle() : QString());
    m_title->setAlignment(Qt::AlignCenter);
    centerLayout->addWidget(m_title, 1, Qt::AlignCenter);

    // ---- 系统按钮 ----
    m_minButton->setObjectName(QStringLiteral("QESFramelessMinButton"));
    m_maxButton->setObjectName(QStringLiteral("QESFramelessMaxButton"));
    m_closeButton->setObjectName(QStringLiteral("QESFramelessCloseButton"));
    applyStandardIcon(Minimize);
    applyStandardIcon(Maximize);
    applyStandardIcon(Close);

    QPushButton* buttons[3] = { m_minButton, m_maxButton, m_closeButton };
    for (int i = 0; i < 3; ++i) {
        buttons[i]->setFlat(true);
        buttons[i]->setFixedSize(40, m_height - 4);
        buttons[i]->setFocusPolicy(Qt::NoFocus);
    }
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
    layout->addWidget(m_minButton);
    layout->addWidget(m_maxButton);
    layout->addWidget(m_closeButton);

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
}

// ---------------- 标题 ----------------

void TitleBar::setTitleText(const QString& text)
{
    m_title->setText(text);
}

QString TitleBar::titleText() const
{
    return m_title->text();
}

void TitleBar::setTitleAlignment(Qt::Alignment alignment)
{
    m_title->setAlignment(alignment);
    QHBoxLayout* centerLayout = qobject_cast<QHBoxLayout*>(m_centerArea->layout());
    if (!centerLayout) {
        return;
    }
    Qt::Alignment itemAlignment = Qt::AlignVCenter;
    if (alignment & Qt::AlignLeft) {
        itemAlignment |= Qt::AlignLeft;
    } else if (alignment & Qt::AlignRight) {
        itemAlignment |= Qt::AlignRight;
    } else {
        itemAlignment |= Qt::AlignHCenter;
    }
    centerLayout->setAlignment(m_title, itemAlignment);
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

void TitleBar::addToolWidget(QWidget* widget, const QString& owner)
{
    if (!widget) {
        return;
    }
    m_toolArea->layout()->addWidget(widget);
    registerInteractive(widget, owner);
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

bool TitleBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window) {
        if (event->type() == QEvent::WindowTitleChange) {
            m_title->setText(m_window->windowTitle());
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

    switch (which) {
    case Minimize:
        button->setIcon(style()->standardIcon(QStyle::SP_TitleBarMinButton));
        break;
    case Close:
        button->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
        break;
    case Maximize:
        button->setIcon(style()->standardIcon(m_window && m_window->isMaximized()
                                                  ? QStyle::SP_TitleBarNormalButton
                                                  : QStyle::SP_TitleBarMaxButton));
        break;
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

    if (child == m_menuBar || child == m_minButton
        || child == m_maxButton || child == m_closeButton) {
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
