#include "DefaultBypassSwitchWidget.h"

#include <QClipboard>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

DefaultBypassSwitchWidget::DefaultBypassSwitchWidget(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("QESPermissionBypassPage"));

    QLabel* title = new QLabel(QStringLiteral("权限加载开关"), this);
    title->setObjectName(QStringLiteral("QESPermissionBypassTitle"));

    QLabel* intro = new QLabel(
        QStringLiteral("权限管理是框架级安全能力，不能通过插件 enable=false 绕过。"
                       "只有将下方解锁串写入 QESRuntime.json 顶层 permissionBypassToken，"
                       "重启后才会跳过权限加载；未配置或配置错误时强制启用登录与权限校验。"),
        this);
    intro->setWordWrap(true);

    m_state = new QLabel(QStringLiteral("当前状态：权限校验已启用"), this);
    m_state->setObjectName(QStringLiteral("QESPermissionBypassState"));
    m_configHint = new QLabel(this);
    m_configHint->setWordWrap(true);
    m_configHint->hide();

    QGroupBox* box = new QGroupBox(QStringLiteral("权限解锁串（仅管理员可操作）"), this);

    m_tokenEdit = new QLineEdit(box);
    m_tokenEdit->setObjectName(QStringLiteral("QESPermissionBypassTokenEdit"));
    m_tokenEdit->setReadOnly(true);
    m_tokenEdit->setPlaceholderText(QStringLiteral("仅管理员可查看"));

    QPushButton* copyBtn = new QPushButton(QStringLiteral("复制"), box);
    connect(copyBtn, &QPushButton::clicked, this, [this]() {
        if (QClipboard* cb = QGuiApplication::clipboard())
            cb->setText(m_tokenEdit->text());
        setMessage(QStringLiteral("解锁串已复制到剪贴板"), false);
    });

    QHBoxLayout* tokenRow = new QHBoxLayout();
    tokenRow->setContentsMargins(0, 0, 0, 0);
    tokenRow->addWidget(m_tokenEdit, 1);
    tokenRow->addWidget(copyBtn);

    m_rotateBtn  = new QPushButton(QStringLiteral("重新生成解锁串"), box);
    m_applyBtn   = new QPushButton(QStringLiteral("写入配置并跳过权限加载"), box);
    m_restoreBtn = new QPushButton(QStringLiteral("恢复权限管理"), box);
    m_applyBtn->setObjectName(QStringLiteral("QESPermissionSaveBtn"));

    QHBoxLayout* btnRow = new QHBoxLayout();
    btnRow->setContentsMargins(0, 0, 0, 0);
    btnRow->addWidget(m_rotateBtn);
    btnRow->addWidget(m_applyBtn);
    btnRow->addWidget(m_restoreBtn);
    btnRow->addStretch(1);

    QLabel* tip = new QLabel(
        QStringLiteral("「写入配置并跳过权限加载」会记录解锁串，重启后程序不再显示登录窗、"
                       "所有控件按无权限校验放行；「恢复权限管理」会清除配置并吊销当前解锁串，"
                       "重启后重新强制登录与权限校验。"),
        box);
    tip->setWordWrap(true);

    QVBoxLayout* boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(12, 12, 12, 12);
    boxLayout->setSpacing(10);
    boxLayout->addLayout(tokenRow);
    boxLayout->addLayout(btnRow);
    boxLayout->addWidget(tip);

    m_message = new QLabel(this);
    m_message->setWordWrap(true);
    m_message->hide();

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);
    root->addWidget(title);
    root->addWidget(intro);
    root->addWidget(m_state);
    root->addWidget(m_configHint);
    root->addWidget(box);
    root->addWidget(m_message);
    root->addStretch(1);

    connect(m_rotateBtn, &QPushButton::clicked,
            this, &DefaultBypassSwitchWidget::rotateRequested);
    connect(m_applyBtn, &QPushButton::clicked, this, [this]() {
        const QString token = m_tokenEdit->text().trimmed();
        if (token.isEmpty()) {
            setMessage(QStringLiteral("当前没有可用解锁串，请先重新生成"), true);
            return;
        }
        emit applyToConfigRequested(token);
    });
    connect(m_restoreBtn, &QPushButton::clicked, this, [this]() {
        emit restoreRequested();
    });

    setStatus(false, false, false);
}

void DefaultBypassSwitchWidget::setStatus(bool bypassed, bool configHasToken, bool canManage)
{
    m_canManage = canManage;
    m_rotateBtn->setEnabled(canManage);
    m_applyBtn->setEnabled(canManage);
    m_restoreBtn->setEnabled(canManage);
    m_tokenEdit->setEnabled(canManage);

    if (!canManage) {
        m_state->setText(QStringLiteral("当前登录用户不是管理员，无法设置权限加载开关"));
    } else if (bypassed) {
        m_state->setText(QStringLiteral("当前状态：已通过解锁串跳过权限加载"));
    } else {
        m_state->setText(QStringLiteral("当前状态：权限校验已启用"));
    }

    if (configHasToken) {
        m_configHint->setText(bypassed
            ? QStringLiteral("配置文件中的解锁串已生效，重启后仍跳过权限加载。")
            : QStringLiteral("配置文件中已填写解锁串，重启后生效；"
                             "若重启后仍要求登录，说明该串与当前数据库不匹配。"));
        m_configHint->show();
    } else {
        m_configHint->setText(QStringLiteral("配置文件中尚未填写解锁串，重启后仍强制加载权限管理。"));
        m_configHint->show();
    }
}

void DefaultBypassSwitchWidget::setToken(const QString& token)
{
    m_tokenEdit->setText(token);
}

void DefaultBypassSwitchWidget::setMessage(const QString& message, bool error)
{
    m_message->setText(message);
    m_message->setStyleSheet(error ? QStringLiteral("color:#E53935;")
                                   : QStringLiteral("color:#43A047;"));
    m_message->setVisible(!message.isEmpty());
}
