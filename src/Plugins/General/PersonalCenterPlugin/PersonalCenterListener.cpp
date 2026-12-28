#include "PersonalCenterListener.h"
#include "PersonalCenterDialog.h"

#include <PermissionManager.h>
#include <PermissionGuard.h>
#include <PermissionRegistry.h>

#include "AppWindow.h"
#include "FramelessMessageBox.h"
#include "TitleBar.h"
#include "TitleBarProvider.h"
#include <QESCore/Log.h>

#include <QToolButton>
#include <QWidget>

namespace {
/// 与 PersonalCenterPlugin.json 的 name 一致，同时作为权限树父节点 key
const char kOwnerName[] = "PersonalCenterPlugin";
} // namespace

// 权限树父节点名即插件名，勾选该节点可整组授权下面所有权限点
QES_REGISTER_PERMISSION_GROUP(kOwnerName, kOwnerName,
                              "个人中心插件权限分组")

PersonalCenterListener::PersonalCenterListener(QObject* parent)
    : QObject(parent)
{
}

PersonalCenterListener::~PersonalCenterListener()
{
    shutdown();
}

void PersonalCenterListener::onWindowReady(QES::ui::AppWindow& shell)
{
    Q_UNUSED(shell);

    QES::frameless::TitleBarProvider* provider =
            QES::frameless::TitleBarProvider::instance();
    if (!provider || !provider->titleBar()) {
        QES_LOGW("PersonalCenterPlugin: 无边框标题栏不可用，个人中心按钮未创建");
        return;
    }

    m_button = new QToolButton();
    m_button->setObjectName(QStringLiteral("QESPersonalCenterButton"));
    m_button->setText(QStringLiteral("个人中心"));
    m_button->setToolTip(QStringLiteral("个人中心"));
    m_button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_button->setIconSize(QSize(16, 16));
    m_button->setAutoRaise(true);
    m_button->setFocusPolicy(Qt::NoFocus);
    m_button->setFixedHeight(28);
    m_button->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    connect(m_button, &QToolButton::clicked, this, &PersonalCenterListener::openDialog);

    // 挂载在工具目录首位：通过描述结构声明归属/唯一 id 与置顶顺序
    QES::frameless::ToolWidgetDesc tool;
    tool.button      = m_button;
    tool.owner       = ownerName();
    tool.id          = QStringLiteral("personal.center");
    tool.insertFirst = true;
    provider->titleBar()->addToolWidget(tool);
    // 声明权限点 personal.center 并绑定按钮显隐，父节点为插件名。
    // 守卫在未登录或没有授权时都会隐藏按钮，因此未登录不显示个人中心。
    QES_PERMISSION_BIND(m_button, "personal.center", "个人中心",
                        PermissionType::Button, kOwnerName,
                        "查看和修改个人信息");

    PermissionManager* mgr = PermissionManager::instance();
    connect(mgr, &PermissionManager::usersChanged,
            this, &PersonalCenterListener::onUsersChanged);
    connect(mgr, &PermissionManager::errorOccurred,
            this, &PersonalCenterListener::onErrorOccurred);
    connect(mgr, &PermissionManager::loggedOut,
            this, &PersonalCenterListener::onLoggedOut);
}

void PersonalCenterListener::shutdown()
{
    QObject::disconnect(this, nullptr, nullptr, nullptr);
    QObject::disconnect(PermissionManager::instance(), nullptr, this, nullptr);
    if (QES::frameless::TitleBarProvider* provider =
            QES::frameless::TitleBarProvider::instance()) {
        if (provider->titleBar())
            provider->titleBar()->removeByOwner(ownerName());
    }
    m_button = nullptr;
    delete m_dialog;
    m_dialog = nullptr;
}

void PersonalCenterListener::openDialog()
{
    PermissionManager* mgr = PermissionManager::instance();
    if (!mgr->isLoggedIn() || !mgr->currentUser().isValid()) {
        QES::frameless::FramelessMessageBox::information(
                    QES::ui::AppWindow::instance(),
                    QStringLiteral("提示"), QStringLiteral("请先登录后再访问个人中心"));
        return;
    }

    if (!m_dialog) {
        QWidget* host = QES::ui::AppWindow::instance();
        m_dialog = new PersonalCenterDialog(host);
        connect(m_dialog, &PersonalCenterDialog::updateUserRequested,
                this, &PersonalCenterListener::onUpdateUserRequested);
    }
    m_waitingSave = false;
    m_dialog->setUser(mgr->currentUser());
    m_dialog->show();
    m_dialog->raise();
    m_dialog->activateWindow();
}

void PersonalCenterListener::onUpdateUserRequested(const QVariantMap& data)
{
    PermissionManager* mgr = PermissionManager::instance();
    m_beforeSave  = mgr->currentUser();
    m_waitingSave = true;
    mgr->updateUser(Permission::userInfoFromMap(data));
}

void PersonalCenterListener::onUsersChanged(const QList<UserInfo>& users)
{
    Q_UNUSED(users);
    if (!m_dialog)
        return;
    PermissionManager* mgr = PermissionManager::instance();
    const UserInfo current = mgr->currentUser();
    m_dialog->setUser(current);
    if (m_waitingSave) {
        m_waitingSave = false;
        const bool changed = current.displayName != m_beforeSave.displayName
                || current.description != m_beforeSave.description
                || current.passwordHash != m_beforeSave.passwordHash;
        m_dialog->setMessage(changed ? QStringLiteral("个人信息已保存")
                                     : QStringLiteral("未检测到信息变更"),
                             false);
    }
}

void PersonalCenterListener::onErrorOccurred(const QString& message)
{
    if (m_waitingSave) {
        m_waitingSave = false;
        if (m_dialog)
            m_dialog->setMessage(QStringLiteral("保存失败：%1").arg(message), true);
    }
}

void PersonalCenterListener::onLoggedOut()
{
    m_waitingSave = false;
    if (m_dialog) {
        m_dialog->hide();
        m_dialog->setUser(UserInfo());
    }
}
