#include "DefaultLoginWidget.h"

#include <QColor>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPushButton>
#include <QRadialGradient>
#include <QTimer>
#include <QVBoxLayout>

namespace QES {
namespace permission {
namespace detail {

namespace {
/// 从自绘子控件找到登录卡片，读取皮肤注入的调色板
const ::DefaultLoginWidget* loginHost(const QWidget* widget)
{
    return qobject_cast<const ::DefaultLoginWidget*>(widget->window());
}

/// 读取宿主卡片当前颜色；宿主不存在时退回内置默认色
QColor cardColor(const QWidget* widget, ::DefaultLoginWidget::ColorRole role)
{
    const ::DefaultLoginWidget* host = loginHost(widget);
    return host ? host->loginColor(role) : ::DefaultLoginWidget::defaultColor(role);
}
} // namespace

void drawLoginIcon(QPainter& painter, LoginIcon icon,
                   const QRectF& rect, const QColor& color)
{
    painter.save();
    const qreal s = qMin(rect.width(), rect.height()) / 24.0;
    painter.translate(rect.left() + (rect.width() - 24.0 * s) / 2.0,
                      rect.top() + (rect.height() - 24.0 * s) / 2.0);
    painter.scale(s, s);
    painter.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    QPainterPath path;
    switch (icon) {
    case LoginIcon::User:
        // Lucide "user": 圆头 + 肩部弧线
        painter.drawEllipse(QRectF(8.0, 4.0, 8.0, 8.0));
        path.moveTo(4.0, 21.0);
        path.cubicTo(4.0, 17.5, 7.5, 15.0, 12.0, 15.0);
        path.cubicTo(16.5, 15.0, 20.0, 17.5, 20.0, 21.0);
        painter.drawPath(path);
        break;
    case LoginIcon::Lock:
        // Lucide "lock": 锁体 + 上方半圆锁梁
        painter.drawRoundedRect(QRectF(3.0, 11.0, 18.0, 11.0), 2.0, 2.0);
        path.moveTo(7.0, 11.0);
        path.lineTo(7.0, 7.0);
        path.arcTo(QRectF(7.0, 2.0, 10.0, 10.0), 180.0, 180.0);
        path.lineTo(17.0, 11.0);
        painter.drawPath(path);
        break;
    }
    painter.restore();
}

LoginFieldEdit::LoginFieldEdit(LoginIcon icon, QWidget* parent)
    : QLineEdit(parent)
    , m_icon(icon)
{
    setObjectName(icon == LoginIcon::User
                  ? QStringLiteral("QESLoginUserEdit")
                  : QStringLiteral("QESLoginPasswordEdit"));
    if (icon == LoginIcon::Lock) {
        setEchoMode(QLineEdit::Password);
    }
    setFixedHeight(42);
}

QSize LoginFieldEdit::sizeHint() const
{
    QSize s = QLineEdit::sizeHint();
    s.setWidth(qMax(s.width(), 220));
    s.setHeight(42);
    return s;
}

void LoginFieldEdit::paintEvent(QPaintEvent* event)
{
    const QColor fieldBg   = cardColor(this, ::DefaultLoginWidget::FieldBg);
    const QColor border    = cardColor(this, ::DefaultLoginWidget::FieldBorder);
    const QColor accent    = cardColor(this, ::DefaultLoginWidget::Accent);
    const QColor iconColor = cardColor(this, ::DefaultLoginWidget::FieldIcon);

    // 先画底板与图标，再由基类绘制文字（QSS 已将基类背景与边框置为透明）
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool focused = hasFocus();
        QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

        p.setPen(Qt::NoPen);
        p.setBrush(fieldBg);
        p.drawRoundedRect(r, 6.0, 6.0);

        if (focused) {
            QColor glow = accent;
            glow.setAlpha(70);
            p.setPen(QPen(glow, 3.0));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(r.adjusted(-1.0, -1.0, 1.0, 1.0), 7.0, 7.0);
        }
        p.setPen(QPen(focused ? accent : border, 1.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, 6.0, 6.0);

        drawLoginIcon(p, m_icon,
                      QRectF(13.0, (height() - 18.0) / 2.0, 18.0, 18.0),
                      focused ? accent : iconColor);
    }
    QLineEdit::paintEvent(event);
}

LoginAvatar::LoginAvatar(QWidget* parent)
    : QWidget(parent)
{
    setFixedSize(64, 64);
}

void LoginAvatar::paintEvent(QPaintEvent*)
{
    const QColor top       = cardColor(this, ::DefaultLoginWidget::AvatarTop);
    const QColor bottom    = cardColor(this, ::DefaultLoginWidget::AvatarBottom);
    const QColor border    = cardColor(this, ::DefaultLoginWidget::Accent);
    const QColor iconColor = cardColor(this, ::DefaultLoginWidget::AvatarIcon);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);

    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0.0, top);
    g.setColorAt(1.0, bottom);
    p.setBrush(g);
    p.setPen(QPen(border, 1.0));
    p.drawEllipse(r);

    QColor ring = iconColor;
    ring.setAlpha(90);
    p.setPen(QPen(ring, 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(r.adjusted(4.0, 4.0, -4.0, -4.0));

    drawLoginIcon(p, LoginIcon::User, r.adjusted(16.0, 16.0, -16.0, -16.0), iconColor);
}

} // namespace detail
} // namespace permission
} // namespace QES

DefaultLoginWidget::DefaultLoginWidget(QWidget* parent)
    : QWidget(parent)
    , m_userEdit(new QES::permission::detail::LoginFieldEdit(
          QES::permission::detail::LoginIcon::User, this))
    , m_passwordEdit(new QES::permission::detail::LoginFieldEdit(
          QES::permission::detail::LoginIcon::Lock, this))
    , m_errorLabel(new QLabel(this))
    , m_loginBtn(new QPushButton(QStringLiteral("登 录"), this))
    , m_cancelBtn(new QPushButton(QStringLiteral("取 消"), this))
    , m_closeBtn(new QPushButton(QStringLiteral("×"), this))
{
    // 皮肤未加载时的深色兜底；正常运行时由皮肤 QSS 的 qproperty-* 覆盖
    for (int i = 0; i < ColorRoleCount; ++i)
        m_colors[i] = defaultColor(ColorRole(i));

    setObjectName(QStringLiteral("QESLoginRoot"));
    setWindowTitle(QStringLiteral("登录"));
    setFixedSize(424, 560);
    // 圆角卡片 + 柔和投影：窗口四角真正透明，呈现悬浮登录页的观感
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    // 不在这里调用 setStyleSheet：交由 qApp 的全局皮肤 QSS 统一配色

    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));

    m_errorLabel->setObjectName(QStringLiteral("QESLoginErrorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setMinimumHeight(30);
    m_errorLabel->hide();

    m_loginBtn->setObjectName(QStringLiteral("QESLoginSubmitBtn"));
    m_loginBtn->setFixedWidth(160);
    m_loginBtn->setDefault(true);
    m_loginBtn->setCursor(Qt::PointingHandCursor);

    m_cancelBtn->setObjectName(QStringLiteral("QESLoginCancelBtn"));
    m_cancelBtn->setFixedWidth(160);
    m_cancelBtn->setCursor(Qt::PointingHandCursor);

    m_closeBtn->setObjectName(QStringLiteral("QESLoginCloseBtn"));
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    m_closeBtn->setToolTip(QStringLiteral("退出"));
    connect(m_closeBtn, &QPushButton::clicked, this, &QWidget::close);

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(40, 34, 40, 34);
    root->setSpacing(0);

    QHBoxLayout* topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum));
    topRow->addWidget(m_closeBtn);
    root->addLayout(topRow);
    root->addSpacing(12);

    root->addWidget(new QES::permission::detail::LoginAvatar(this), 0, Qt::AlignHCenter);
    root->addSpacing(16);

    QLabel* title = new QLabel(QStringLiteral("欢迎回来"), this);
    title->setObjectName(QStringLiteral("QESLoginTitle"));
    title->setAlignment(Qt::AlignCenter);
    root->addWidget(title);
    root->addSpacing(6);

    QLabel* subtitle = new QLabel(QStringLiteral("登录 QES 控制台，继续您的工作"), this);
    subtitle->setObjectName(QStringLiteral("QESLoginSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    root->addWidget(subtitle);
    root->addSpacing(24);

    QFrame* separator = new QFrame(this);
    separator->setObjectName(QStringLiteral("QESLoginSeparator"));
    separator->setFrameShape(QFrame::HLine);
    root->addWidget(separator);
    root->addSpacing(24);

    QLabel* userLabel = new QLabel(QStringLiteral("用户名"), this);
    userLabel->setObjectName(QStringLiteral("QESLoginFieldLabel"));
    root->addWidget(userLabel);
    root->addSpacing(6);
    root->addWidget(m_userEdit);
    root->addSpacing(18);

    QLabel* passwordLabel = new QLabel(QStringLiteral("密码"), this);
    passwordLabel->setObjectName(QStringLiteral("QESLoginFieldLabel"));
    root->addWidget(passwordLabel);
    root->addSpacing(6);
    root->addWidget(m_passwordEdit);
    root->addSpacing(10);

    root->addWidget(m_errorLabel);
    root->addSpacing(16);

    root->addWidget(m_loginBtn, 0, Qt::AlignHCenter);
    root->addSpacing(26);
    root->addWidget(m_cancelBtn, 0, Qt::AlignHCenter);
    root->addSpacing(18);

    root->addStretch(1);

    QLabel* footer = new QLabel(QStringLiteral("QES · 安全访问控制"), this);
    footer->setObjectName(QStringLiteral("QESLoginFooter"));
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);

    refreshStyle();
}

QColor DefaultLoginWidget::defaultColor(ColorRole role)
{
    static const QColor kDefaults[ColorRoleCount] = {
        QColor(QStringLiteral("#0D1B2A")),   // CardTop
        QColor(QStringLiteral("#10263F")),   // CardBottom
        QColor(QStringLiteral("#2E5FA3")),   // Border
        QColor(QStringLiteral("#061018")),   // Shadow
        QColor(QStringLiteral("#1A5D8A")),   // Glow
        QColor(QStringLiteral("#00E5FF")),   // Accent
        QColor(QStringLiteral("#081421")),   // FieldBg
        QColor(QStringLiteral("#2E5FA3")),   // FieldBorder
        QColor(QStringLiteral("#B3E5FC")),   // FieldIcon
        QColor(QStringLiteral("#1E90FF")),   // AvatarTop
        QColor(QStringLiteral("#1565C0")),   // AvatarBottom
        QColor(QStringLiteral("#FFFFFF")),   // AvatarIcon
    };
    return (role >= 0 && role < ColorRoleCount) ? kDefaults[role] : QColor();
}

QColor DefaultLoginWidget::loginColor(ColorRole role) const
{
    if (role < 0 || role >= ColorRoleCount) {
        return QColor();
    }
    return m_colors[role];
}

void DefaultLoginWidget::setLoginColor(ColorRole role, const QColor& color)
{
    if (role >= 0 && role < ColorRoleCount && color.isValid() && m_colors[role] != color) {
        m_colors[role] = color;
        refreshStyle();
    }
}

void DefaultLoginWidget::refreshStyle()
{
    QPalette pal = palette();
    pal.setColor(QPalette::PlaceholderText, loginColor(FieldIcon));
    m_userEdit->setPalette(pal);
    m_passwordEdit->setPalette(pal);
    update();
    for (QWidget* child : findChildren<QWidget*>()) {
        child->update();
    }
}

bool DefaultLoginWidget::event(QEvent* event)
{
    // qApp->setStyleSheet 会应用 qproperty-* 并派发 StyleChange；
    // 排队到下一轮事件循环，确保所有属性写入完成后再统一重绘自绘部分。
    if (event->type() == QEvent::StyleChange
        || event->type() == QEvent::PaletteChange) {
        QTimer::singleShot(0, this, &DefaultLoginWidget::refreshStyle);
    }
    return QWidget::event(event);
}

void DefaultLoginWidget::clear()
{
    m_userEdit->clear();
    m_passwordEdit->clear();
    setErrorMessage(QString());
}

void DefaultLoginWidget::setErrorMessage(const QString& error)
{
    m_errorLabel->setText(error);
    m_errorLabel->setVisible(!error.isEmpty());
}

QString DefaultLoginWidget::userName() const
{ return m_userEdit->text(); }

QString DefaultLoginWidget::passWord() const
{ return m_passwordEdit->text(); }

QPushButton* DefaultLoginWidget::loginButton() const
{ return m_loginBtn; }

QPushButton* DefaultLoginWidget::cancelButton() const
{ return m_cancelBtn; }

void DefaultLoginWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF card = QRectF(rect()).adjusted(12.0, 12.0, -12.0, -12.0);
    const qreal radius = 14.0;
    const QColor shadowColor = loginColor(Shadow);
    const QColor glowColor = loginColor(Glow);
    const QColor borderColor = loginColor(Border);
    const QColor accentColor = loginColor(Accent);

    // 柔和外阴影（逐层扩散）
    p.setPen(Qt::NoPen);
    for (int i = 6; i >= 1; --i) {
        QRectF shadow = card.adjusted(-i * 1.6, -i * 1.6, i * 1.6, i * 1.6);
        QColor c = shadowColor;
        c.setAlpha(10 + (7 - i) * 5);
        p.setBrush(c);
        p.drawRoundedRect(shadow, radius + i, radius + i);
    }

    // 卡片主渐变背景
    QLinearGradient bg(card.topLeft(), card.bottomLeft());
    bg.setColorAt(0.0, loginColor(CardTop));
    bg.setColorAt(1.0, loginColor(CardBottom));
    p.setBrush(bg);
    p.drawRoundedRect(card, radius, radius);

    QPainterPath clip;
    clip.addRoundedRect(card, radius, radius);
    p.save();
    p.setClipPath(clip);

    // 顶部柔光与科技感装饰圆环
    QRadialGradient glow(QPointF(card.center().x(), card.top() - 30.0), card.width() * 0.85);
    QColor glowStart = glowColor;
    glowStart.setAlpha(95);
    QColor glowEnd = loginColor(CardTop);
    glowEnd.setAlpha(0);
    glow.setColorAt(0.0, glowStart);
    glow.setColorAt(1.0, glowEnd);
    p.setBrush(glow);
    p.drawRect(card);

    QColor ring = borderColor;
    ring.setAlpha(50);
    p.setPen(QPen(ring, 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QRectF(card.right() - 130.0, card.top() - 90.0, 220.0, 220.0));
    p.drawEllipse(QRectF(card.right() - 95.0, card.top() - 55.0, 150.0, 150.0));

    // 顶部高光渐变细线
    QLinearGradient accent(card.left(), card.top(), card.right(), card.top());
    QColor accentStart = accentColor;
    accentStart.setAlpha(210);
    QColor accentEnd = loginColor(AvatarTop);
    accentEnd.setAlpha(40);
    accent.setColorAt(0.0, accentStart);
    accent.setColorAt(1.0, accentEnd);
    p.setPen(QPen(accent, 2.0));
    p.drawLine(QPointF(card.left() + radius, card.top() + 1.0),
               QPointF(card.right() - radius, card.top() + 1.0));
    p.restore();

    p.setPen(QPen(borderColor, 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(card.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
}

void DefaultLoginWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragPos = event->globalPos() - window()->frameGeometry().topLeft();
    }
    QWidget::mousePressEvent(event);
}

void DefaultLoginWidget::mouseMoveEvent(QMouseEvent* event)
{
    if ((event->buttons() & Qt::LeftButton) && !m_dragPos.isNull()) {
        window()->move(event->globalPos() - m_dragPos);
    }
    QWidget::mouseMoveEvent(event);
}
