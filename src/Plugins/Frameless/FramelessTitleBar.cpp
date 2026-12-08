#include "FramelessTitleBar.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMenuBar>
#include <QPushButton>
#include <QStyle>

namespace QES {
namespace frameless {

FramelessTitleBar::FramelessTitleBar(QMainWindow* window, QWidget* parent)
    : QWidget(parent)
    , m_window(window)
    , m_menuBar(nullptr)
    , m_title(new QLabel(this))
    , m_minButton(new QPushButton(this))
    , m_maxButton(new QPushButton(this))
    , m_closeButton(new QPushButton(this))
{
    setObjectName(QStringLiteral("QESFramelessTitleBar"));
    setFixedHeight(32);

    m_title->setObjectName(QStringLiteral("QESFramelessTitle"));
    m_title->setText(window ? window->windowTitle() : QString());
    m_title->setAlignment(Qt::AlignCenter);

    // 系统按钮：用标准图标，避免引入资源文件
    m_minButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarMinButton));
    m_maxButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarMaxButton));
    m_closeButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    QPushButton* buttons[3] = { m_minButton, m_maxButton, m_closeButton };
    for (int i = 0; i < 3; ++i) {
        buttons[i]->setFlat(true);
        buttons[i]->setFixedSize(40, 28);
        buttons[i]->setFocusPolicy(Qt::NoFocus);
    }
    m_minButton->setToolTip(QStringLiteral("最小化"));
    m_maxButton->setToolTip(QStringLiteral("最大化 / 还原"));
    m_closeButton->setToolTip(QStringLiteral("关闭"));

    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 0, 2, 0);
    layout->setSpacing(2);
    layout->addWidget(m_title, 1);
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

void FramelessTitleBar::embedMenuBar(QMenuBar* bar)
{
    if (!bar || m_menuBar) {
        return;
    }
    m_menuBar = bar;

    // 菜单栏插入标题栏最左侧，与系统按钮同排
    QHBoxLayout* layout = qobject_cast<QHBoxLayout*>(this->layout());
    bar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    layout->insertWidget(0, bar, 0);
    layout->insertStretch(1, 0);
    bar->show();
}

QMenuBar* FramelessTitleBar::takeMenuBar()
{
    if (!m_menuBar) {
        return nullptr;
    }
    QHBoxLayout* layout = qobject_cast<QHBoxLayout*>(this->layout());
    layout->removeWidget(m_menuBar);
    m_menuBar->setParent(nullptr);
    QMenuBar* bar = m_menuBar;
    m_menuBar = nullptr;
    return bar;
}

bool FramelessTitleBar::hitTestCaption(const QPoint& globalPos) const
{
    if (!isVisible()) {
        return false;
    }
    const QPoint localPos = mapFromGlobal(globalPos);
    if (!rect().contains(localPos)) {
        return false;
    }

    // 菜单栏与系统按钮区域不属于拖拽区（否则点击菜单会变成拖动窗口）
    QWidget* child = childAt(localPos);
    if (child && (child == m_menuBar || child == m_minButton
                  || child == m_maxButton || child == m_closeButton)) {
        return false;
    }
    return true;
}

bool FramelessTitleBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window) {
        if (event->type() == QEvent::WindowTitleChange) {
            m_title->setText(m_window->windowTitle());
        } else if (event->type() == QEvent::WindowStateChange) {
            m_maxButton->setIcon(style()->standardIcon(
                m_window->isMaximized() ? QStyle::SP_TitleBarNormalButton
                                        : QStyle::SP_TitleBarMaxButton));
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace frameless
} // namespace QES
