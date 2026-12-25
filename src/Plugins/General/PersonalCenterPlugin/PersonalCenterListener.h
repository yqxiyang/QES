#ifndef PERSONALCENTERLISTENER_H
#define PERSONALCENTERLISTENER_H

#include <QObject>
#include <AppWindowListener.h>
#include "PermissionTypes.h"

class QToolButton;
class PersonalCenterDialog;

/**
 * @brief 个人中心界面装配（UiExtension 的 AppWindowListener 实现）
 *
 * 在标题栏工具目录首位挂载「个人中心」按钮并声明权限点 personal.center；
 * 点击后弹出 PersonalCenterDialog，保存请求转交 PermissionManager::updateUser，
 * 由 usersChanged / errorOccurred 回填结果。
 */
class PersonalCenterListener : public QObject,
                               public QES::ui::AppWindowListener
{
    Q_OBJECT

public:
    explicit PersonalCenterListener(QObject* parent = nullptr);
    ~PersonalCenterListener() Q_DECL_OVERRIDE;

    // AppWindowListener interface
    void onWindowReady(QES::ui::AppWindow& shell) Q_DECL_OVERRIDE;

private slots:
    void openDialog();
    void onUpdateUserRequested(const QVariantMap& data);
    void onUsersChanged(const QList<UserInfo>& users);
    void onErrorOccurred(const QString& message);
    void onLoggedOut();

private:
    void shutdown();

    QToolButton*          m_button = nullptr;
    PersonalCenterDialog* m_dialog = nullptr;
    bool                  m_waitingSave = false;
    UserInfo              m_beforeSave;
};

#endif // PERSONALCENTERLISTENER_H
