#ifndef QES_PERMISSION_DEFAULTLOGINWIDGET_H
#define QES_PERMISSION_DEFAULTLOGINWIDGET_H

#include <QColor>
#include <QLineEdit>
#include <QWidget>

class QLabel;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QPoint;
class QPushButton;
class QRectF;

namespace QES {
namespace permission {
namespace detail {

/// Lucide 线性图标类型（24x24 视口，stroke-width 2，圆角端点）
enum class LoginIcon { User, Lock };

/// 在指定矩形内绘制 Lucide 线性图标
void drawLoginIcon(QPainter& painter, LoginIcon icon,
                   const QRectF& rect, const QColor& color);

/// 带前置线性图标的输入框；背景/边框/图标全部自绘，避免受全局 QSS 矩形底色覆盖
class LoginFieldEdit : public QLineEdit
{
public:
    explicit LoginFieldEdit(LoginIcon icon, QWidget* parent = nullptr);
    QSize sizeHint() const Q_DECL_OVERRIDE;

protected:
    void paintEvent(QPaintEvent* event) Q_DECL_OVERRIDE;

private:
    LoginIcon m_icon;
};

/// 圆形渐变头像徽章
class LoginAvatar : public QWidget
{
public:
    explicit LoginAvatar(QWidget* parent = nullptr);
    QSize sizeHint() const Q_DECL_OVERRIDE { return QSize(64, 64); }

protected:
    void paintEvent(QPaintEvent* event) Q_DECL_OVERRIDE;
};

} // namespace detail
} // namespace permission
} // namespace QES

/// 网站风格的登录卡片，只负责控件，不含任何服务/存储/线程逻辑。
/// 所有颜色（含自绘部分）由当前皮肤 QSS 通过 qproperty-* 注入，切肤时自动刷新。
class DefaultLoginWidget : public QWidget
{
    Q_OBJECT

    Q_PROPERTY(QColor loginCardTop READ loginCardTop WRITE setLoginCardTop)
    Q_PROPERTY(QColor loginCardBottom READ loginCardBottom WRITE setLoginCardBottom)
    Q_PROPERTY(QColor loginBorder READ loginBorder WRITE setLoginBorder)
    Q_PROPERTY(QColor loginShadow READ loginShadow WRITE setLoginShadow)
    Q_PROPERTY(QColor loginGlow READ loginGlow WRITE setLoginGlow)
    Q_PROPERTY(QColor loginAccent READ loginAccent WRITE setLoginAccent)
    Q_PROPERTY(QColor loginFieldBg READ loginFieldBg WRITE setLoginFieldBg)
    Q_PROPERTY(QColor loginFieldBorder READ loginFieldBorder WRITE setLoginFieldBorder)
    Q_PROPERTY(QColor loginFieldIcon READ loginFieldIcon WRITE setLoginFieldIcon)
    Q_PROPERTY(QColor loginAvatarTop READ loginAvatarTop WRITE setLoginAvatarTop)
    Q_PROPERTY(QColor loginAvatarBottom READ loginAvatarBottom WRITE setLoginAvatarBottom)
    Q_PROPERTY(QColor loginAvatarIcon READ loginAvatarIcon WRITE setLoginAvatarIcon)

public:
    enum ColorRole {
        CardTop, CardBottom, Border, Shadow, Glow, Accent,
        FieldBg, FieldBorder, FieldIcon,
        AvatarTop, AvatarBottom, AvatarIcon,
        ColorRoleCount
    };

    explicit DefaultLoginWidget(QWidget* parent = nullptr);
    ~DefaultLoginWidget() override = default;

    QColor loginColor(ColorRole role) const;
    /// 内置兜底配色（皮肤未加载时使用）
    static QColor defaultColor(ColorRole role);

    QColor loginCardTop() const    { return loginColor(CardTop); }
    QColor loginCardBottom() const { return loginColor(CardBottom); }
    QColor loginBorder() const     { return loginColor(Border); }
    QColor loginShadow() const     { return loginColor(Shadow); }
    QColor loginGlow() const       { return loginColor(Glow); }
    QColor loginAccent() const     { return loginColor(Accent); }
    QColor loginFieldBg() const    { return loginColor(FieldBg); }
    QColor loginFieldBorder() const{ return loginColor(FieldBorder); }
    QColor loginFieldIcon() const  { return loginColor(FieldIcon); }
    QColor loginAvatarTop() const  { return loginColor(AvatarTop); }
    QColor loginAvatarBottom() const { return loginColor(AvatarBottom); }
    QColor loginAvatarIcon() const { return loginColor(AvatarIcon); }

    void setLoginCardTop(const QColor& c)    { setLoginColor(CardTop, c); }
    void setLoginCardBottom(const QColor& c) { setLoginColor(CardBottom, c); }
    void setLoginBorder(const QColor& c)     { setLoginColor(Border, c); }
    void setLoginShadow(const QColor& c)     { setLoginColor(Shadow, c); }
    void setLoginGlow(const QColor& c)       { setLoginColor(Glow, c); }
    void setLoginAccent(const QColor& c)     { setLoginColor(Accent, c); }
    void setLoginFieldBg(const QColor& c)    { setLoginColor(FieldBg, c); }
    void setLoginFieldBorder(const QColor& c){ setLoginColor(FieldBorder, c); }
    void setLoginFieldIcon(const QColor& c)  { setLoginColor(FieldIcon, c); }
    void setLoginAvatarTop(const QColor& c)  { setLoginColor(AvatarTop, c); }
    void setLoginAvatarBottom(const QColor& c) { setLoginColor(AvatarBottom, c); }
    void setLoginAvatarIcon(const QColor& c) { setLoginColor(AvatarIcon, c); }

    void clear();
    void setErrorMessage(const QString& error);
    QString userName() const;
    QString passWord() const;
    QPushButton* loginButton() const;
    QPushButton* cancelButton() const;

protected:
    bool event(QEvent* event) Q_DECL_OVERRIDE;
    void paintEvent(QPaintEvent* event) Q_DECL_OVERRIDE;
    void mousePressEvent(QMouseEvent* event) Q_DECL_OVERRIDE;
    void mouseMoveEvent(QMouseEvent* event) Q_DECL_OVERRIDE;

private:
    void setLoginColor(ColorRole role, const QColor& color);
    void refreshStyle();

    QES::permission::detail::LoginFieldEdit* m_userEdit;
    QES::permission::detail::LoginFieldEdit* m_passwordEdit;
    QLabel*      m_errorLabel;
    QPushButton* m_loginBtn;
    QPushButton* m_cancelBtn;
    QPushButton* m_closeBtn;
    QPoint       m_dragPos;
    QColor       m_colors[ColorRoleCount];
};

#endif // QES_PERMISSION_DEFAULTLOGINWIDGET_H
