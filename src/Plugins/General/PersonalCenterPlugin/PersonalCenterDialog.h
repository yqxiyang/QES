#ifndef PERSONALCENTERDIALOG_H
#define PERSONALCENTERDIALOG_H

#include <FramelessDialog.h>

#include <QVariantMap>
#include <QList>
#include <functional>
#include "PermissionTypes.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

/**
 * @brief 个人中心对话框（查看并修改当前登录用户信息）
 *
 * 用户名、角色、创建/更新时间只读；可修改显示名、描述与密码。
 * 保存请求以 QVariantMap 发出，由 PersonalCenterClient 交给
 * PermissionManager::updateUser 异步落库，再通过 usersChanged 回填最新快照。
 */
class PersonalCenterDialog : public QES::frameless::FramelessDialog
{
    Q_OBJECT

public:
    explicit PersonalCenterDialog(QWidget* parent = nullptr);
    ~PersonalCenterDialog() override;

    /// 用最新用户快照刷新表单；清空密码输入与临时提示
    void setUser(const UserInfo& user);
    /// 显示操作反馈（保存成功 / 失败原因）
    void setMessage(const QString& message, bool error = false);

signals:
    void updateUserRequested(const QVariantMap& user);

private slots:
    void onSaveClicked();
    void onCloseClicked();

private:
    /// 其它插件通过 PersonalFieldRegistry 注入的扩展字段槽位
    struct FieldSlot
    {
        QWidget* widget = nullptr;
        std::function<void(QWidget*, const UserInfo&)> updater;
    };

    UserInfo    m_user;
    QList<FieldSlot> m_fieldSlots;
    QLineEdit*  m_userNameEdit = nullptr;
    QLineEdit*  m_displayNameEdit = nullptr;
    QLineEdit*  m_descriptionEdit = nullptr;
    QLineEdit*  m_rolesEdit = nullptr;
    QLabel*     m_createdLabel = nullptr;
    QLabel*     m_updatedLabel = nullptr;
    QLineEdit*  m_newPasswordEdit = nullptr;
    QLineEdit*  m_confirmPasswordEdit = nullptr;
    QLabel*     m_statusLabel = nullptr;
    QPushButton* m_saveBtn = nullptr;
};

#endif // PERSONALCENTERDIALOG_H
