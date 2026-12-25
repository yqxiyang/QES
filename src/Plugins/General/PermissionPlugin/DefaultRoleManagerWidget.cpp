#include "DefaultRoleManagerWidget.h"
#include "WidgetSupport.h"

#include "FramelessMessageBox.h"
#include <PermissionTypes.h>

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <QLabel>
using Permission::detail::checkedPermissionKeys;
using Permission::detail::fillList;
using Permission::detail::fillPermissionTree;
using Permission::detail::restoreSelected;
using Permission::detail::setItemCheckRecursive;
using Permission::detail::syncParentCheckState;

namespace {

quint32 roleIdOf(const RoleInfo& r) { return r.roleId; }
QString roleNameOf(const RoleInfo& r) { return r.roleName; }
bool isBuiltinAdminRole(const RoleInfo& r)
{ return r.roleName == Permission::builtinAdminRoleName(); }

void setTreeItemCheckable(QTreeWidgetItem* item, bool checkable)
{
    if (!item) return;
    Qt::ItemFlags flags = item->flags();
    if (checkable)
        flags |= Qt::ItemIsUserCheckable;
    else
        flags &= ~Qt::ItemIsUserCheckable;
    item->setFlags(flags);
    for (int i = 0; i < item->childCount(); ++i)
        setTreeItemCheckable(item->child(i), checkable);
}

} // namespace

DefaultRoleManagerWidget::DefaultRoleManagerWidget(QObject* parent)
    : IRoleManagerWidget(parent)
    , m_widget(new QWidget())
    , m_list(new QListWidget(m_widget))
    , m_formBox(new QGroupBox(m_widget))
    , m_nameEdit(new QLineEdit(m_formBox))
    , m_enabledCheck(new QCheckBox(m_formBox))
    , m_descriptionEdit(new QLineEdit(m_formBox))
    , m_pointTree(new QTreeWidget(m_formBox))
    , m_saveBtn(new QPushButton(QStringLiteral("保存角色"), m_formBox))
{
    m_widget->setObjectName(QStringLiteral("QESPermissionRolePage"));

    QHBoxLayout* bar = new QHBoxLayout();
    bar->setContentsMargins(0, 0, 0, 0);
    QPushButton* addBtn = new QPushButton(QStringLiteral("新增"), m_widget);
    m_deleteBtn = new QPushButton(QStringLiteral("删除"), m_widget);
    QPushButton* refreshBtn = new QPushButton(QStringLiteral("刷新"), m_widget);
    bar->addWidget(addBtn);
    bar->addWidget(m_deleteBtn);
    bar->addStretch(1);
    bar->addWidget(refreshBtn);

    m_list->setObjectName(QStringLiteral("QESPermissionRoleList"));
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setMinimumWidth(170);
    m_list->setMaximumWidth(230);

    m_formBox->setTitle(QStringLiteral("角色详情"));
    m_nameEdit->setPlaceholderText(QStringLiteral("角色名称"));
    m_enabledCheck->setText(QStringLiteral("启用该角色"));
    m_enabledCheck->setChecked(true);
    m_descriptionEdit->setPlaceholderText(QStringLiteral("角色说明"));
    m_pointTree->setObjectName(QStringLiteral("QESPermissionPointCheckTree"));
    m_pointTree->setHeaderHidden(true);
    m_pointTree->setSelectionMode(QAbstractItemView::NoSelection);
    m_pointTree->setMinimumHeight(180);
    m_saveBtn->setObjectName(QStringLiteral("QESPermissionSaveBtn"));
    m_saveBtn->setDefault(true);
    m_lockHint = new QLabel(
                QStringLiteral("内置管理员角色默认拥有 * 全部权限，受保护不可修改或删除"),
                m_formBox);
    m_lockHint->setWordWrap(true);
    m_lockHint->hide();

    QFormLayout* form = new QFormLayout(m_formBox);
    form->setContentsMargins(12, 12, 12, 12);
    form->setLabelAlignment(Qt::AlignRight);
    form->addRow(QStringLiteral("角色名"), m_nameEdit);
    form->addRow(QStringLiteral("状态"), m_enabledCheck);
    form->addRow(QStringLiteral("描述"), m_descriptionEdit);
    form->addRow(QStringLiteral(""), m_lockHint);
    form->addRow(QStringLiteral(""), new QLabel(QStringLiteral("权限点（勾选插件名即全选）")));
    form->addRow(QStringLiteral(""), m_pointTree);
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

    connect(addBtn, &QPushButton::clicked, this, &DefaultRoleManagerWidget::onAddClicked);
    connect(m_deleteBtn, &QPushButton::clicked, this, &DefaultRoleManagerWidget::onDeleteClicked);
    connect(refreshBtn, &QPushButton::clicked, this, &DefaultRoleManagerWidget::onRefreshClicked);
    connect(m_saveBtn, &QPushButton::clicked, this, &DefaultRoleManagerWidget::onSaveClicked);
    connect(m_list, &QListWidget::itemSelectionChanged,
            this, &DefaultRoleManagerWidget::onSelectionChanged);
    connect(m_pointTree, &QTreeWidget::itemChanged,
            this, &DefaultRoleManagerWidget::onPointCheckChanged);
    m_list->setCurrentRow(0);
}

QWidget* DefaultRoleManagerWidget::widget() { return m_widget; }
void DefaultRoleManagerWidget::show() { if (m_widget) m_widget->show(); }
void DefaultRoleManagerWidget::hide() { if (m_widget) m_widget->hide(); }

void DefaultRoleManagerWidget::setRoles(const QList<RoleInfo>& roles)
{
    const quint32 previousId = currentRole().roleId;
    const QString pendingName = m_pendingName;
    m_pendingName.clear();
    m_creating = false;
    m_roles = roles;

    fillList(m_list, m_roles, roleIdOf, roleNameOf);
    if (!restoreSelected(m_list, m_roles, roleIdOf, roleNameOf, previousId, pendingName))
        enterCreateMode();
}

void DefaultRoleManagerWidget::setPermissionPoints(const QList<PermissionPoint>& points)
{
    m_points = points;
    syncCurrentForm();
}

void DefaultRoleManagerWidget::refreshPointChecks(const QStringList& selected)
{
    fillPermissionTree(m_pointTree, m_points, selected,
                       Permission::superPermissionKey());
}

RoleInfo DefaultRoleManagerWidget::currentRole() const
{
    QListWidgetItem* item = m_list->currentItem();
    if (!item) return RoleInfo();
    const quint32 id = item->data(Qt::UserRole).toUInt();
    for (const RoleInfo& r : m_roles)
        if (r.roleId == id) return r;
    return RoleInfo();
}

void DefaultRoleManagerWidget::fillForm(const RoleInfo& role)
{
    m_creating = false;
    m_editingId = role.roleId;
    const bool builtinAdmin = isBuiltinAdminRole(role);
    m_formBox->setTitle(builtinAdmin ? QStringLiteral("内置管理员角色（只读）")
                                     : QStringLiteral("编辑角色"));
    m_nameEdit->setText(role.roleName);
    m_enabledCheck->setChecked(role.enabled);
    m_descriptionEdit->setText(role.description);
    // 内置管理员只存 "*"，展示时展开为全选，直观体现拥有全部权限
    QStringList showKeys = role.permissionKeys;
    if (builtinAdmin && showKeys.contains(Permission::superPermissionKey())) {
        showKeys.clear();
        showKeys << Permission::superPermissionKey();
        for (const PermissionPoint& p : m_points)
            showKeys << p.permissionKey;
    }
    refreshPointChecks(showKeys);
    setFormReadOnly(builtinAdmin);
}

void DefaultRoleManagerWidget::enterCreateMode()
{
    m_creating = true;
    m_editingId = 0;
    m_formBox->setTitle(QStringLiteral("新增角色"));
    m_nameEdit->clear();
    m_enabledCheck->setChecked(true);
    m_descriptionEdit->clear();
    refreshPointChecks(QStringList());
    setFormReadOnly(false);
}

void DefaultRoleManagerWidget::setFormReadOnly(bool readOnly)
{
    m_nameEdit->setEnabled(!readOnly);
    m_enabledCheck->setEnabled(!readOnly);
    m_descriptionEdit->setEnabled(!readOnly);
    // 只读时保留树的启用态与勾选渲染，仅去掉条目的可勾选标志，禁止交互。
    // 修改 flags 会让 QTreeWidget 发出 itemChanged，必须屏蔽本控件的联动处理，
    // 否则处于 PartiallyChecked 的父节点会被当成用户操作而再次触发整组勾选。
    const bool updating = m_updatingChecks;
    m_updatingChecks = true;
    for (int i = 0; i < m_pointTree->topLevelItemCount(); ++i)
        setTreeItemCheckable(m_pointTree->topLevelItem(i), !readOnly);
    m_updatingChecks = updating;
    m_saveBtn->setEnabled(!readOnly);
    m_deleteBtn->setEnabled(!readOnly);
    m_lockHint->setVisible(readOnly);
}

void DefaultRoleManagerWidget::syncCurrentForm()
{
    if (m_creating) {
        refreshPointChecks(QStringList());
        return;
    }
    const RoleInfo r = currentRole();
    if (r.isValid())
        fillForm(r);
    else
        enterCreateMode();
}

QStringList DefaultRoleManagerWidget::checkedPointKeys() const
{ return checkedPermissionKeys(m_pointTree, Permission::superPermissionKey()); }

void DefaultRoleManagerWidget::onPointCheckChanged(QTreeWidgetItem* item, int column)
{
    if (m_updatingChecks || column != 0 || !item)
        return;
    m_updatingChecks = true;
    const QString key = item->data(0, Qt::UserRole).toString();
    Qt::CheckState state = item->checkState(0);
    if (key != Permission::superPermissionKey()) {
        // 组节点只允许「全选 / 全不选」两种显式状态，避免点击后残留 PartiallyChecked
        if (item->childCount() > 0)
            state = (state == Qt::Unchecked) ? Qt::Unchecked : Qt::Checked;
        // 勾选父节点（插件名）= 全选其下权限点；取消同理
        setItemCheckRecursive(item, state);
        // 自底向上重算所有祖先的三态（全选/部分/未选）
        for (QTreeWidgetItem* p = item->parent(); p; p = p->parent())
            syncParentCheckState(p);
    }
    m_updatingChecks = false;
}

void DefaultRoleManagerWidget::onSelectionChanged()
{
    if (m_creating)
        return;
    const RoleInfo r = currentRole();
    if (r.isValid())
        fillForm(r);
    else
        enterCreateMode();
}

void DefaultRoleManagerWidget::onAddClicked()
{
    m_list->clearSelection();
    enterCreateMode();
    m_nameEdit->setFocus();
}

void DefaultRoleManagerWidget::onRefreshClicked()
{
    emit refreshRequested();
}

void DefaultRoleManagerWidget::onSaveClicked()
{
    if (!m_creating && isBuiltinAdminRole(currentRole())) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"),
                    QStringLiteral("内置管理员角色的 * 权限受保护，不可修改"));
        return;
    }
    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"), QStringLiteral("角色名不能为空"));
        return;
    }

    RoleInfo r;
    r.roleId             = m_creating ? 0 : m_editingId;
    r.roleName           = name;
    r.enabled            = m_enabledCheck->isChecked();
    r.description        = m_descriptionEdit->text().trimmed();
    r.permissionKeys     = checkedPointKeys();

    m_pendingName = name;
    if (m_creating)
        emit addRoleRequested(Permission::roleInfoToMap(r));
    else
        emit updateRoleRequested(Permission::roleInfoToMap(r));
}

void DefaultRoleManagerWidget::onDeleteClicked()
{
    if (m_creating) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"), QStringLiteral("请先选择要删除的角色"));
        return;
    }
    const RoleInfo r = currentRole();
    if (!r.isValid())
        return;
    if (isBuiltinAdminRole(r)) {
        QES::frameless::FramelessMessageBox::warning(
                    m_widget, QStringLiteral("提示"),
                    QStringLiteral("内置管理员角色受保护，不可删除"));
        return;
    }
    if (QES::frameless::FramelessMessageBox::question(
                m_widget, QStringLiteral("确认"),
                QStringLiteral("确定要删除角色 %1 吗？").arg(r.roleName))
            == QMessageBox::Yes) {
        m_creating = true;
        m_editingId = 0;
        emit removeRoleRequested(int(r.roleId));
    }
}
