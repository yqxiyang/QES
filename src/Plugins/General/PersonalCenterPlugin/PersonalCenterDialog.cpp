#include "PersonalCenterDialog.h"

#include "PersonalFieldRegistry.h"

#include <PermissionManager.h>

#include "FramelessWindowOptions.h"
#include "TitleBar.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace {

QString formatTime(const QDateTime& dt)
{
    return dt.isValid() ? dt.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                        : QStringLiteral("-");
}

QString roleNamesOf(const UserInfo& user)
{
    PermissionManager* mgr = PermissionManager::instance();
    QStringList names;
    for (const RoleInfo& role : mgr->roles()) {
        if (user.roleIds.contains(role.roleId))
            names.append(role.roleName);
    }
    return names.isEmpty() ? QStringLiteral("-") : names.join(QStringLiteral("、"));
}

QES::frameless::FramelessWindowOptions makeOptions()
{
    QES::frameless::FramelessWindowOptions opt;
    opt.resizable      = false;
    opt.minimizable    = false;
    opt.maximizable    = false;
    opt.title          = QStringLiteral("个人中心");
    return opt;
}

} // namespace

PersonalCenterDialog::PersonalCenterDialog(QWidget* parent)
    : QES::frameless::FramelessDialog(parent, makeOptions())
{
    setObjectName(QStringLiteral("QESPersonalCenterDialog"));

    if (QES::frameless::TitleBar* bar = titleBar())
        bar->setTitleText(QStringLiteral("个人中心"));
    setWindowTitle(QStringLiteral("个人中心"));

    QWidget* content = new QWidget(this);
    content->setObjectName(QStringLiteral("QESPersonalCenterContent"));
    setContent(content);

    QVBoxLayout* root = new QVBoxLayout(content);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    QGroupBox* infoBox = new QGroupBox(QStringLiteral("个人信息"), content);
    m_userNameEdit = new QLineEdit(infoBox);
    m_userNameEdit->setReadOnly(true);
    m_displayNameEdit = new QLineEdit(infoBox);
    m_displayNameEdit->setPlaceholderText(QStringLiteral("显示名称（留空则显示登录账号）"));
    m_descriptionEdit = new QLineEdit(infoBox);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("备注说明"));
    m_rolesEdit = new QLineEdit(infoBox);
    m_rolesEdit->setReadOnly(true);
    m_createdLabel = new QLabel(infoBox);
    m_updatedLabel = new QLabel(infoBox);

    QFormLayout* infoForm = new QFormLayout(infoBox);
    infoForm->setContentsMargins(12, 12, 12, 12);
    infoForm->setLabelAlignment(Qt::AlignRight);
    infoForm->addRow(QStringLiteral("用户名"), m_userNameEdit);
    infoForm->addRow(QStringLiteral("显示名"), m_displayNameEdit);
    infoForm->addRow(QStringLiteral("描述"), m_descriptionEdit);
    infoForm->addRow(QStringLiteral("所属角色"), m_rolesEdit);
    infoForm->addRow(QStringLiteral("创建时间"), m_createdLabel);
    infoForm->addRow(QStringLiteral("更新时间"), m_updatedLabel);
    root->addWidget(infoBox);

    // 其它插件注册的扩展资料字段（无人注册时不创建分组，界面保持原样）
    const QList<QES::personal::PersonalFieldDesc> extraFields =
            QES::personal::PersonalFieldRegistry::instance()->fields();
    if (!extraFields.isEmpty()) {
        QGroupBox* extraBox = new QGroupBox(QStringLiteral("扩展信息"), content);
        QFormLayout* extraForm = new QFormLayout(extraBox);
        extraForm->setContentsMargins(12, 12, 12, 12);
        extraForm->setLabelAlignment(Qt::AlignRight);
        for (int i = 0; i < extraFields.size(); ++i) {
            const QES::personal::PersonalFieldDesc& desc = extraFields.at(i);
            QWidget* field = desc.factory ? desc.factory(extraBox) : nullptr;
            if (!field) {
                continue;
            }
            extraForm->addRow(desc.label.isEmpty() ? desc.id : desc.label, field);
            if (desc.updater) {
                FieldSlot slot;
                slot.widget  = field;
                slot.updater = desc.updater;
                m_fieldSlots.append(slot);
            }
        }
        root->addWidget(extraBox);
    }

    QGroupBox* pwdBox = new QGroupBox(QStringLiteral("修改密码（留空表示不修改）"), content);
    m_newPasswordEdit = new QLineEdit(pwdBox);
    m_newPasswordEdit->setEchoMode(QLineEdit::Password);
    m_newPasswordEdit->setPlaceholderText(QStringLiteral("新密码"));
    m_confirmPasswordEdit = new QLineEdit(pwdBox);
    m_confirmPasswordEdit->setEchoMode(QLineEdit::Password);
    m_confirmPasswordEdit->setPlaceholderText(QStringLiteral("再次输入新密码"));

    QFormLayout* pwdForm = new QFormLayout(pwdBox);
    pwdForm->setContentsMargins(12, 12, 12, 12);
    pwdForm->setLabelAlignment(Qt::AlignRight);
    pwdForm->addRow(QStringLiteral("新密码"), m_newPasswordEdit);
    pwdForm->addRow(QStringLiteral("确认密码"), m_confirmPasswordEdit);
    root->addWidget(pwdBox);

    m_statusLabel = new QLabel(content);
    m_statusLabel->setObjectName(QStringLiteral("QESPersonalCenterStatus"));
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setMinimumHeight(20);
    root->addWidget(m_statusLabel);

    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->addStretch(1);
    QPushButton* closeBtn = new QPushButton(QStringLiteral("关闭"), content);
    m_saveBtn = new QPushButton(QStringLiteral("保存修改"), content);
    m_saveBtn->setObjectName(QStringLiteral("QESPersonalCenterSaveBtn"));
    m_saveBtn->setDefault(true);
    buttons->addWidget(closeBtn);
    buttons->addWidget(m_saveBtn);
    root->addLayout(buttons);

    resize(440, 420);

    connect(m_saveBtn, &QPushButton::clicked, this, &PersonalCenterDialog::onSaveClicked);
    connect(closeBtn, &QPushButton::clicked, this, &PersonalCenterDialog::onCloseClicked);
}

PersonalCenterDialog::~PersonalCenterDialog()
{
}

void PersonalCenterDialog::setUser(const UserInfo& user)
{
    m_user = user;
    m_userNameEdit->setText(user.userName);
    m_displayNameEdit->setText(user.displayName);
    m_descriptionEdit->setText(user.description);
    m_rolesEdit->setText(roleNamesOf(user));
    m_createdLabel->setText(formatTime(user.createdAt));
    m_updatedLabel->setText(formatTime(user.updatedAt));
    m_newPasswordEdit->clear();
    m_confirmPasswordEdit->clear();

    // 通知插件注册的扩展字段刷新为最新用户快照
    for (int i = 0; i < m_fieldSlots.size(); ++i) {
        const FieldSlot& slot = m_fieldSlots.at(i);
        if (slot.widget && slot.updater) {
            slot.updater(slot.widget, user);
        }
    }
}

void PersonalCenterDialog::setMessage(const QString& message, bool error)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(error ? QStringLiteral("color: #e06c75;")
                                       : QStringLiteral("color: #98c379;"));
    m_saveBtn->setEnabled(true);
}

void PersonalCenterDialog::onSaveClicked()
{
    if (!m_user.isValid()) {
        setMessage(QStringLiteral("未获取到当前登录用户信息"), true);
        return;
    }
    const QString newPwd  = m_newPasswordEdit->text();
    const QString confirm = m_confirmPasswordEdit->text();
    if (newPwd != confirm) {
        setMessage(QStringLiteral("两次输入的新密码不一致"), true);
        return;
    }

    UserInfo updated = m_user;
    updated.displayName  = m_displayNameEdit->text().trimmed();
    updated.description  = m_descriptionEdit->text().trimmed();
    // 留空表示不修改密码；非空由 PermissionStore 加盐摘要后落库
    updated.passwordHash = newPwd;

    m_saveBtn->setEnabled(false);
    m_statusLabel->setText(QStringLiteral("正在保存..."));
    emit updateUserRequested(Permission::userInfoToMap(updated));
}

void PersonalCenterDialog::onCloseClicked()
{
    hide();
}
