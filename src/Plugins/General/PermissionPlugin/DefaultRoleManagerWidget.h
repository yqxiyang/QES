#ifndef QES_PERMISSION_DEFAULTROLEMANAGERWIDGET_H
#define QES_PERMISSION_DEFAULTROLEMANAGERWIDGET_H

#include "IPermissionWidgets.h"

#include <QList>
#include <QString>

class QCheckBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

/// IRoleManagerWidget 默认实现：左侧角色列表 + 右侧可编辑详情与权限点勾选
/// 只产出内容控件，由 DefaultAdminCenterWidget 组装。
class DefaultRoleManagerWidget : public IRoleManagerWidget
{
    Q_OBJECT
public:
    explicit DefaultRoleManagerWidget(QObject* parent = nullptr);
    ~DefaultRoleManagerWidget() override = default;

    QWidget* widget() Q_DECL_OVERRIDE;
    void show() Q_DECL_OVERRIDE;
    void hide() Q_DECL_OVERRIDE;
    void setRoles(const QList<RoleInfo>& roles) Q_DECL_OVERRIDE;
    void setPermissionPoints(const QList<PermissionPoint>& points) Q_DECL_OVERRIDE;

private slots:
    void onAddClicked();
    void onDeleteClicked();
    void onRefreshClicked();
    void onSaveClicked();
    void onSelectionChanged();
    void onPointCheckChanged(QTreeWidgetItem* item, int column);

private:
    RoleInfo currentRole() const;
    void refreshPointChecks(const QStringList& selected);
    void fillForm(const RoleInfo& role);
    void enterCreateMode();
    void syncCurrentForm();
    void setFormReadOnly(bool readOnly);
    QStringList checkedPointKeys() const;

    QWidget*        m_widget = nullptr;
    QListWidget*    m_list   = nullptr;
    QGroupBox*      m_formBox = nullptr;
    QLineEdit*      m_nameEdit = nullptr;
    QCheckBox*      m_enabledCheck = nullptr;
    QLineEdit*      m_descriptionEdit = nullptr;
    QTreeWidget*    m_pointTree = nullptr;
    QPushButton*    m_saveBtn = nullptr;
    QPushButton*    m_deleteBtn = nullptr;
    QLabel*         m_lockHint = nullptr;

    QList<RoleInfo>        m_roles;
    QList<PermissionPoint> m_points;
    bool                   m_creating = false;
    quint32                m_editingId = 0;
    QString                m_pendingName;
    bool                   m_updatingChecks = false;
};

#endif // QES_PERMISSION_DEFAULTROLEMANAGERWIDGET_H
