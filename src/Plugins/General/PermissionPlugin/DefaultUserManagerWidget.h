#ifndef QES_PERMISSION_DEFAULTUSERMANAGERWIDGET_H
#define QES_PERMISSION_DEFAULTUSERMANAGERWIDGET_H

#include "IPermissionWidgets.h"

#include <QList>
#include <QString>

class QCheckBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QWidget;

/// IUserManagerWidget 默认实现：左侧用户列表 + 右侧可编辑详情表单
/// 只产出内容控件（不自行包无边框窗口），由 DefaultAdminCenterWidget 组装。
class DefaultUserManagerWidget : public IUserManagerWidget
{
    Q_OBJECT
public:
    explicit DefaultUserManagerWidget(QObject* parent = nullptr);
    ~DefaultUserManagerWidget() override = default;

    QWidget* widget() Q_DECL_OVERRIDE;
    void show() Q_DECL_OVERRIDE;
    void hide() Q_DECL_OVERRIDE;
    void setUsers(const QList<UserInfo>& users) Q_DECL_OVERRIDE;
    void setRoles(const QList<RoleInfo>& roles) Q_DECL_OVERRIDE;

private slots:
    void onAddClicked();
    void onDeleteClicked();
    void onRefreshClicked();
    void onSaveClicked();
    void onSelectionChanged();

private:
    UserInfo currentUser() const;
    void refreshRoleChecks(const QList<quint32>& selected);
    void fillForm(const UserInfo& user);
    void enterCreateMode();
    void setAdminFieldsLocked(bool locked);
    QList<quint32> checkedRoleIds() const;

    QWidget*        m_widget = nullptr;
    QListWidget*    m_list   = nullptr;
    QGroupBox*      m_formBox = nullptr;
    QLineEdit*      m_userNameEdit = nullptr;
    QLineEdit*      m_displayNameEdit = nullptr;
    QLineEdit*      m_passwordEdit = nullptr;
    QCheckBox*      m_enabledCheck = nullptr;
    QLineEdit*      m_descriptionEdit = nullptr;
    QListWidget*    m_roleChecks = nullptr;
    QPushButton*    m_saveBtn = nullptr;
    QPushButton*    m_deleteBtn = nullptr;
    QLabel*         m_lockHint = nullptr;

    QList<UserInfo> m_users;
    QList<RoleInfo> m_roles;
    bool            m_creating = false;
    quint32         m_editingId = 0;
    QString         m_pendingName;  ///< 保存后优先选中的用户名
};

#endif // QES_PERMISSION_DEFAULTUSERMANAGERWIDGET_H
