#include "DefaultLogin.h"
#include "DefaultLoginWidget.h"

#include <QGuiApplication>
#include <QPushButton>
#include <QScreen>
#include <QWidget>

// 注册器在 PermissionWidgetFactory 构造函数内，这里不做静态注册
DefaultLogin::DefaultLogin(QObject* parent)
    : ILoginWidget(parent)
    , m_widget(new DefaultLoginWidget())
{
    // 登录页为自绘圆角无边框卡片（居中显示、可拖拽），不套 Frameless 标题栏；
    // 关闭按钮触发 QWidget::close()，由 PermissionClient 的事件过滤器走退出流程。
    QObject::connect(m_widget->loginButton(), &QPushButton::clicked,
                     this, [this]() {
        const QString u = m_widget->userName();
        const QString p = m_widget->passWord();
        if (u.isEmpty() || p.isEmpty()) {
            m_widget->setErrorMessage(QStringLiteral("用户名和密码不能为空"));
            return;
        }
        emit loginRequested(u, p);
    });
    QObject::connect(m_widget->cancelButton(), &QPushButton::clicked,
                     this, [this]() { emit canceled(); });
}

DefaultLogin::~DefaultLogin()
{
    delete m_widget;
    m_widget = nullptr;
}

QWidget* DefaultLogin::widget()
{ return m_widget; }

void DefaultLogin::show()
{
    if (!m_widget)
        return;
    if (!m_centered) {
        if (QScreen* screen = QGuiApplication::primaryScreen())
            m_widget->move(screen->availableGeometry().center() - m_widget->rect().center());
        m_centered = true;
    }
    m_widget->show();
}

void DefaultLogin::hide()
{ if (m_widget) m_widget->hide(); }

void DefaultLogin::setMessage(const QString& message)
{ if (m_widget) m_widget->setErrorMessage(message); }

void DefaultLogin::clear()
{ if (m_widget) m_widget->clear(); }
