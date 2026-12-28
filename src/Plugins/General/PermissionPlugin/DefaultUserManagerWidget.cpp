#include "DefaultUserManagerWidget.h"
#include "WidgetSupport.h"

#include "FramelessMessageBox.h"
#include <PermissionTypes.h>

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

using Permission::detail::checkedIds;
using Permission::detail::fillCheckList;
using Permission::detail::fillList;
using Permission::detail::restoreSelected;

namespace {

quint32 userIdOf(const UserInfo& u) { return u.userId; }
QString userNameOf(const UserInfo& u) { return u.userName; }
QString userLabelOf(const UserInfo& u)
{
    return u.displayName.isEmpty()
            ? u.userName
            : u.userName + QStringLiteral(" (") + u.displayName + QStringLiteral(")");
}

quint32 roleIdOf(const RoleInfo& r) { return r.roleId; }
QString roleNameOf(const RoleInfo& r) { return r.roleName; }
bool isBuiltinAdminUser(const UserInfo& u)
{ return u.userName == Permission::builtinAdminUserName(); }

} // namespace

DefaultUserManagerWidget::DefaultUserManagerWidget(QObject* parent)
    : IUserManagerWidget(parent)
    , m_widget(new QWidget())
    , m_list(new QListWidget(m_widget))
    , m_formBox(new QGroupBox(m_widget))
    , m_userNameEdit(new QLineEdit(m_formBox))
    , m_displayNameEdit(new QLineEdit(m_formBox))
    , m_passwordEdit(new QLineEdit(m_formBox))
    , m_enabledCheck(new QCheckBox(m_formBox))
    , m_descriptionEdit(new QLineEdit(m_formBox))
    , m_roleChecks(new QListWidget(m_formBox))
    , m_saveBtn(new QPushButton(QStringLiteral("保存用户"), m_formBox))
{
    m_widget->setObjectName(QStringLiteral("QESPermissionUserPage"));

    QHBoxLayout* bar = new QHBoxLayout();
    bar->setContentsMargins(0, 0, 0, 0);
    QPushButton* addBtn = new QPushButton(QStringLiteral("新增"), m_widget);
    m_deleteBtn = new QPushButton(QStringLiteral("删除"), m_widget);
    QPushButton* refreshBtn = new QPushButton(QStringLiteral("刷新"), m_widget);
    bar->addWidget(addBtn);
    bar->addWidget(m_deleteBtn);
    bar->addStretch(1);
    bar->addWidget(refreshBtn);

    m_list->setObjectName(QStringLiteral("QESPermissionUserList"));
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setMinimumWidth(190);
    m_list->setMaximumWidth(240);

    m_formBox->setTitle(QStringLiteral("用户详情"));
    m_userNameEdit->setPlaceholderText(QStringLiteral("登录账号"));
    m_displayNameEdit->setPlaceholderText(QStringLiteral("显示名称"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(QStringLiteral("新增时必填；编辑时留空表示不修改"));
    m_enabledCheck->setText(QStringLiteral("启用该账号"));
    m_enabledCheck->setChecked(true);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("备注说明"));
    m_roleChecks->setObjectName(QStringLiteral("QESPermissionRoleCheckList"));
    m_roleChecks->setSelectionMode(QAbstractItemView::NoSelection);
    m_roleChecks->setMinimumHeight(110);
    m_saveBtn->setObjectName(QStringLiteral("QESPermissionSaveBtn"));
    m_saveBtn->setDefault(true);
    m_lockHint = new QLabel(
                QStringLiteral("内置管理员账号默认绑定管理员角色（* 全部权限），"
                               "不可删除、禁用或移除角色；显示名/描述/密码可修改"),
                m_formBox);
    m_lockHint->setWordWrap(true);
    m_lockHint->hide();

    QFormLayout* form = new QFormLayout(m_formBox);
    form->setContentsMargins(12, 12, 12, 12);
    form->setLabelAlignment(Qt::AlignRight);
    form->addRow(QStringLiteral("用户名"), m_userNameEdit);
    form->addRow(QStringLiteral("显示名"), m_displayNameEdit);
    form->addRow(QStringLiteral("密码"), m_passwordEdit);
    form->addRow(QStringLiteral("状态"), m_enabledCheck);
    form->addRow(QStringLiteral("描述"), m_descriptionEdit);
    form->addRow(QStringLiteral(""), m_lockHint);
    form->addRow(QStringLiteral("所属角色"), m_roleChecks);
    form->addRow(m_saveBtn);

    QHBoxLayout* body = new QHBoxLayout();
    body->setContentsMargins(0, 0, 0, 0);
    body->addWidget(m_list, 0);
    body->addWidget(m_formBox, 1);

    QVBoxLayout* root = new QVBoxLayout(m_widget);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);
    root->addLayout(bar);
    root->addLayout(body, 1);

    connect(addBtn, &QPushButton::clicked, this, &DefaultUserManagerWidget::onAddClicked);
    connect(m_deleteBtn, &QPushButton::clicked, this, &DefaultUserManagerWidget::onDeleteClicked);
    connect(refreshBtn, &QPushButton::clicked, this, &DefaultUserManagerWidget::onRefreshClicked);
    connect(m_saveBtn, &QPushButton::clicked, this, &DefaultUserManagerWidget::onSaveClicked);
    connect(m_list, &QListWidget::itemSelectionChanged,
            this, &DefaultUserManagerWidget::onSelectionChanged);

}

QWidget* DefaultUserManagerWidget::widget() { return m_widget; }
void DefaultUserManagerWidget::show() { if (m_widget) m_widget->show(); }
void DefaultUserManagerWidget::hide() { if (m_widget) m_widget->hide(); }

void DefaultUserManagerWidget::setUsers(const QList<UserInfo>& users)
{
    const quint32 previousId = currentUser().userId;
    const QString pendingName = m_pendingName;
    m_pendingName.clear();
    m_creating = false;
    m_users = users;

    fillList(m_list, m_users, userIdOf, userLabelOf);
    if (!restoreSelected(m_list, m_users, userIdOf, userNameOf, previousId, pendingName))
        enterCreateMode();
    QList< QListWidgetItem*> selItem;
    selItem <<  m_list->item(0);
//    m_list->setCurrentItem();
    m_list->setCurrentRow(0);

}

void DefaultUserManagerWidget::setRoles(const QList<RoleInfo>& roles)
{
    m_roles = roles;
    refreshRoleChecks(m_creating ? QList<quint32>() : checkedRoleIds());
}

void DefaultUserManagerWidget::refreshRoleChecks(const QList<quint32>& selected)
{
    fillCheckList(m_roleChecks, m_roles, roleIdOf, roleNameOf, selected);
}

UserInfo DefaultUserManagerWidget::currentUser() const
{
    QListWidgetItem* item = m_list->currentItem();
    if (!item) return UserInfo();
    const quint32 id = item->data(Qt::UserRole).toUInt();
    for (const UserInfo& u : m_users)
        if (u.userId == id) return u;
    return UserInfo();
}

void DefaultUserManagerWidget::fillForm(const UserInfo& user)
{
    m_creating = false;
    m_editingId = user.userId;
    const bool adminUser = isBuiltinAdminUser(user);
    m_formBox->setTitle(adminUser ? QStringLiteral("内置管理员账号（角色受保护）")
                                  : QStringLiteral("编辑用户"));
    m_userNameEdit->setText(user.userName);
    m_displayNameEdit->setText(user.displayName);
    m_passwordEdit->clear();
    m_enabledCheck->setChecked(user.enabled);
    m_descriptionEdit->setText(user.description);
    refreshRoleChecks(user.roleIds);
    setAdminFieldsLocked(adminUser);
}

void DefaultUserManagerWidget::enterCreateMode()
{
    m_creating = true;
    m_editingId = 0;
    m_formBox->setTitle(QStringLiteral("新增用户"));
    m_userNameEdit->clear();
    m_displayNameEdit->clear();
    m_passwordEdit->clear();
    m_enabledCheck->setChecked(true);
    m_descriptionEdit->clear();
    refreshRoleChecks(QList<quint32>());
    setAdminFieldsLocked(false);
}

void DefaultUserManagerWidget::setAdminFieldsLocked(bool locked)
{
    m_userNameEdit->setEnabled(!locked);
    m_enabledCheck->setEnabled(!locked);
    m_roleChecks->setEnabled(!locked);
    m_deleteBtn->setEnabled(!locked);
    m_lockHint->setVisible(locked);
}

QList<quint32> DefaultUserManagerWidget::checkedRoleIds() const
{ return checkedIds(m_roleChecks); }

void DefaultUserManagerWidget::onSelectionChanged()
{
    if (m_creating)
        return;
    const UserInfo u = currentUser();
    if (u.isValid())
        fillForm(u);
    else
        enterCreateMode();
}

void DefaultUserManagerWidget::onAddClicked()
{
    m_list->clearSelection();
    enterCreateMode();
    m_userNameEdit->setFocus();
}

void DefaultUserManagerWidget::onRefreshClicked()
{
    emit refreshRequested();
}

void DefaultUserManagerWidget::onSaveClicked()
{
    const QString name = m_userNameEdit->text().trimmed();
    if (name.isEmpty()) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"), QStringLiteral("用户名不能为空"));
        return;
    }
    const QString plain = m_passwordEdit->text();
    if (m_creating && plain.isEmpty()) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"), QStringLiteral("新增用户必须设置密码"));
        return;
    }

    UserInfo u;
    u.userId       = m_creating ? 0 : m_editingId;
    u.userName     = name;
    u.displayName  = m_displayNameEdit->text().trimmed();
    u.passwordHash = plain;   // Store 负责加盐摘要；编辑留空则不更新密码
    u.enabled      = m_enabledCheck->isChecked();
    u.description  = m_descriptionEdit->text().trimmed();
    u.roleIds      = checkedRoleIds();

    if (!m_creating && isBuiltinAdminUser(currentUser())) {
        // 内置管理员账号：仅放行显示名/描述/密码，角色绑定强制保留管理员角色
        u.userName = Permission::builtinAdminUserName();
        u.enabled  = true;
        for (const RoleInfo& role : m_roles) {
            if (role.roleName == Permission::builtinAdminRoleName()) {
                if (!u.roleIds.contains(role.roleId))
                    u.roleIds.append(role.roleId);
                break;
            }
        }
    }

    m_pendingName = name;
    if (m_creating)
        emit addUserRequested(Permission::userInfoToMap(u));
    else
        emit updateUserRequested(Permission::userInfoToMap(u));
}

void DefaultUserManagerWidget::onDeleteClicked()
{
    if (m_creating) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"), QStringLiteral("请先选择要删除的用户"));
        return;
    }
    const UserInfo u = currentUser();
    if (!u.isValid())
        return;
    if (isBuiltinAdminUser(u)) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"),
                    QStringLiteral("内置管理员账号受保护，不可删除"));
        return;
    }
    if (QES::frameless::FramelessMessageBox::question(
                m_widget, QStringLiteral("确认"),
                QStringLiteral("确定要删除用户 %1 吗？").arg(u.userName))
            == QMessageBox::Yes) {
        m_creating = true;
        m_editingId = 0;
        emit removeUserRequested(int(u.userId));
    }
}
