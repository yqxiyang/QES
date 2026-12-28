#include "PermissionClient.h"

#include <PermissionManager.h>
#include <PermissionGuard.h>
#include <PermissionRegistry.h>
#include "IPermissionWidgets.h"
#include "DefaultAdminCenterWidget.h"
#include "DefaultBypassSwitchWidget.h"

#include "AppWindow.h"
#include "TitleBar.h"
#include "TitleBarProvider.h"
#include <QESCore/Application.h>
#include <QESCore/RuntimeConfig.h>
#include <QESCore/Log.h>

#include <QEvent>
#include <QTimer>
#include <QToolButton>
#include <QWidget>

namespace {
/// 权限插件在标题栏工具目录中的资源归属名（与 PermissionPlugin.json 的 name 一致）
const char kOwnerName[] = "PermissionPlugin";
}

// 权限树父节点名即插件名，勾选该节点可整组授权下面所有权限点
QES_REGISTER_PERMISSION_GROUP("PermissionPlugin", "PermissionPlugin",
                              "权限管理插件权限分组")

PermissionClient::PermissionClient(QObject* parent)
    : QObject(parent)
    , QES::GuiModule()
{
}

PermissionClient::~PermissionClient()
{ shutdown(); }

void PermissionClient::onWindowReady(QES::ui::AppWindow& shell)
{
    Q_UNUSED(shell);

    createWidgets();
    syncToolTreeRoot();

    PermissionManager* mgr = PermissionManager::instance();
    // 本次启动因合法解锁串处于跳过状态：不门禁、不登录，其他插件直接可用
    if (mgr->isBypassed()) {
        QES_LOGD("PermissionPlugin: 已通过解锁串跳过权限加载，不启用首屏门禁");
        return;
    }

    // 首屏门禁与登录窗由插件参数控制（由 UiExtension 注入 plugin 对象）
    const bool loginOnStart = param<bool>("showLoginOnStart", true);
    if (param<bool>("gateMainWindow", true) && loginOnStart)
        QesApp->setMainWindowAccess(false);
    if (loginOnStart)
        showLogin();
}

void PermissionClient::shutdown()
{
    QES::Subscriber::shutdown();
    QObject::disconnect(this, nullptr, nullptr, nullptr);
    QObject::disconnect(PermissionManager::instance(), nullptr, this, nullptr);
    removeAdminToolButton();
    if (m_login) {
        QObject::disconnect(m_login, nullptr, nullptr, nullptr);
        if (QWidget* w = m_login->widget())
            w->removeEventFilter(this);
        delete m_login;
        m_login = nullptr;
    }
    // 组装界面析构时会一并删除三个子界面，这里只清空指针
    delete m_admin;
    m_admin  = nullptr;
    m_users  = nullptr;
    m_roles  = nullptr;
    m_points = nullptr;
    m_bypass = nullptr;
    // 权限核心由 Application 固定管理（退出时统一 stop），这里不停止核心
}

// 创建全部界面并接线：界面信号 -> Manager 命令（异步落库），
// Manager 数据信号 -> 各页面 setXxx（同步最新快照）。所有连接都以界面为 context，
// 界面销毁时 Qt 自动断开。
void PermissionClient::createWidgets()
{
    PermissionWidgetFactory* factory = PermissionWidgetFactory::instance();
    PermissionManager* mgr = PermissionManager::instance();

    // ---------- 登录界面 ----------
    m_login = factory->createLoginWidget();
    if (m_login) {
        QObject::connect(m_login, &ILoginWidget::loginRequested,
                         mgr, &PermissionManager::login);
        // 取消键 / 窗口关闭：未登录不给任何入口，走正规退出流程
        QObject::connect(m_login, &ILoginWidget::canceled,
                         this, [this]() { onLoginCanceled(); });
        QObject::connect(mgr, &PermissionManager::loginSucceeded,
                         this, [this](const UserInfo&) { onLoginSucceeded(); });
        QObject::connect(mgr, &PermissionManager::loggedOut,
                         this, [this]() { onLoggedOut(); });
        QObject::connect(mgr, &PermissionManager::loginFailed,
                         m_login, [this](const QString& msg) {
            m_login->setMessage(msg);
            m_login->show();
        });
        // 登录窗被点 X 关闭时与取消键同义（hide() 不产生 Close 事件）
        if (QWidget* w = m_login->widget())
            w->installEventFilter(this);
    }

    // ---------- 权限管理组装界面（用户 / 角色 / 权限点三页） ----------
    m_admin  = new DefaultAdminCenterWidget(this);
    m_users  = m_admin->userWidget();
    m_roles  = m_admin->roleWidget();
    m_points = m_admin->pointWidget();
    m_bypass = m_admin->bypassWidget();

    if (m_users) {
        QObject::connect(m_users, &IUserManagerWidget::addUserRequested,
                         m_users, [mgr](const QVariantMap& m) {
            mgr->addUser(Permission::userInfoFromMap(m));
        });
        QObject::connect(m_users, &IUserManagerWidget::updateUserRequested,
                         m_users, [mgr](const QVariantMap& m) {
            mgr->updateUser(Permission::userInfoFromMap(m));
        });
        QObject::connect(m_users, &IUserManagerWidget::removeUserRequested,
                         m_users, [mgr](int id) { mgr->removeUser(quint32(id)); });
        QObject::connect(m_users, &IUserManagerWidget::refreshRequested,
                         m_users, [mgr]() { mgr->refresh(); });
        QObject::connect(mgr, &PermissionManager::usersChanged,
                         m_users, [this](const QList<UserInfo>& v) { m_users->setUsers(v); });
        QObject::connect(mgr, &PermissionManager::rolesChanged,
                         m_users, [this](const QList<RoleInfo>& v) { m_users->setRoles(v); });
        m_users->setUsers(mgr->users());
        m_users->setRoles(mgr->roles());
    }

    if (m_roles) {
        QObject::connect(m_roles, &IRoleManagerWidget::addRoleRequested,
                         m_roles, [mgr](const QVariantMap& m) {
            mgr->addRole(Permission::roleInfoFromMap(m));
        });
        QObject::connect(m_roles, &IRoleManagerWidget::updateRoleRequested,
                         m_roles, [mgr](const QVariantMap& m) {
            mgr->updateRole(Permission::roleInfoFromMap(m));
        });
        QObject::connect(m_roles, &IRoleManagerWidget::removeRoleRequested,
                         m_roles, [mgr](int id) { mgr->removeRole(quint32(id)); });
        QObject::connect(m_roles, &IRoleManagerWidget::refreshRequested,
                         m_roles, [mgr]() { mgr->refresh(); });
        QObject::connect(mgr, &PermissionManager::rolesChanged,
                         m_roles, [this](const QList<RoleInfo>& v) { m_roles->setRoles(v); });
        QObject::connect(mgr, &PermissionManager::pointsChanged,
                         m_roles, [this](const QList<PermissionPoint>& v) {
            m_roles->setPermissionPoints(v);
        });
        m_roles->setRoles(mgr->roles());
        m_roles->setPermissionPoints(mgr->permissionPoints());
    }

    if (m_points) {
        QObject::connect(m_points, &IPermissionPointManagerWidget::refreshRequested,
                         m_points, [mgr]() { mgr->refresh(); });
        QObject::connect(mgr, &PermissionManager::pointsChanged,
                         m_points, [this](const QList<PermissionPoint>& v) {
            m_points->setPermissionPoints(v);
        });
        m_points->setPermissionPoints(mgr->permissionPoints());
    }

    // 用户信息变更（如个人中心修改显示名）后同步工具目录根节点标题
    QObject::connect(mgr, &PermissionManager::usersChanged,
                     this, [this](const QList<UserInfo>&) { syncToolTreeRoot(); });

    // ---------- 权限加载开关页（仅管理员可操作） ----------
    if (m_bypass) {
        QObject::connect(m_bypass, &DefaultBypassSwitchWidget::rotateRequested,
                         this, [mgr]() { mgr->rotateBypassToken(); });
        QObject::connect(m_bypass, &DefaultBypassSwitchWidget::applyToConfigRequested,
                         this, [this](const QString& token) {
            if (QES::RuntimeConfig::getInstance()->setPermissionBypassToken(token)) {
                m_bypass->setMessage(
                    QStringLiteral("已写入 QESRuntime.json 顶层 permissionBypassToken，"
                                   "重启后跳过权限加载"), false);
                refreshBypassPage();
            } else {
                m_bypass->setMessage(
                    QStringLiteral("写入 QESRuntime.json 失败，请检查配置文件权限"), true);
            }
        });
        QObject::connect(m_bypass, &DefaultBypassSwitchWidget::restoreRequested,
                         this, [this, mgr]() {
            const bool cleared = QES::RuntimeConfig::getInstance()
                    ->setPermissionBypassToken(QString());
            if (!cleared) {
                m_bypass->setMessage(
                    QStringLiteral("清除配置失败，请手动删除 permissionBypassToken 后重启"), true);
                return;
            }
            // 同时吊销库中解锁串：旧串立即失效，下次启动生成全新随机串
            mgr->revokeBypassToken();
        });
        QObject::connect(mgr, &PermissionManager::bypassTokenGenerated,
                         this, [this](const QString& token) {
            m_bypass->setToken(token);
            m_bypass->setMessage(
                QStringLiteral("已生成新的解锁串，旧串立即失效"), false);
            refreshBypassPage();
        });
        QObject::connect(mgr, &PermissionManager::bypassTokenRevoked,
                         this, [this](bool ok, const QString&) {
            if (!ok)
                return;
            m_bypass->setToken(QString());
            m_bypass->setMessage(
                QStringLiteral("已吊销解锁串并清除配置，重启后恢复权限管理"), false);
            refreshBypassPage();
        });
        QObject::connect(mgr, &PermissionManager::errorOccurred,
                         m_bypass, [this](const QString& message) {
            if (m_bypass)
                m_bypass->setMessage(message, true);
        });
    }
}

void PermissionClient::refreshBypassPage()
{
    if (!m_bypass)
        return;
    PermissionManager* mgr = PermissionManager::instance();
    const bool configHasToken =
            !QES::RuntimeConfig::getInstance()->permissionBypassToken().isEmpty();
    m_bypass->setStatus(mgr->isBypassed(), configHasToken, mgr->canManageBypass());
    m_bypass->setToken(mgr->currentBypassToken());
}

void PermissionClient::syncToolTreeRoot()
{
    QES::frameless::TitleBarProvider* provider =
            QES::frameless::TitleBarProvider::instance();
    if (!provider || !provider->titleBar()) {
        return;
    }
    PermissionManager* mgr = PermissionManager::instance();
    QString name;
    if (mgr->isLoggedIn()) {
        const UserInfo user = mgr->currentUser();
        name = user.displayName.isEmpty() ? user.userName : user.displayName;
    }
    // id 留空表示更新默认根节点；未登录 / 免登录时 title 传空，
    // Frameless 会回退到内置默认标题「游客」
    QES::frameless::ToolRootDesc root;
    root.title = name;
    provider->titleBar()->addToolRoot(root);
}

void PermissionClient::installAdminToolButton()
{
    if (m_adminBtn) {
        return;
    }
    QES::frameless::TitleBarProvider* provider =
            QES::frameless::TitleBarProvider::instance();
    if (!provider || !provider->titleBar()) {
        return;
    }

    m_adminBtn = new QToolButton();
    m_adminBtn->setObjectName(QStringLiteral("QESPermissionAdminButton"));
    m_adminBtn->setText(QStringLiteral("权限管理"));
    m_adminBtn->setToolTip(QStringLiteral("权限管理"));
    m_adminBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_adminBtn->setIconSize(QSize(16, 16));
    m_adminBtn->setAutoRaise(true);
    m_adminBtn->setFocusPolicy(Qt::NoFocus);
    m_adminBtn->setFixedHeight(28);
    m_adminBtn->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    QObject::connect(m_adminBtn, &QToolButton::clicked,
                     this, [this]() {
        if (m_adminBtn->property("qesPermissionAllowed").toBool())
            showAdminCenter();
    });

    QES::frameless::ToolWidgetDesc tool;
    tool.button = m_adminBtn;
    tool.owner  = QString::fromLatin1(kOwnerName);
    tool.id     = QStringLiteral("permission.admin");
    tool.order  = 100;
    provider->titleBar()->addToolWidget(tool);
    // 入口本身是逻辑父权限点；四个子页面权限挂在它下面。
    // 不在入口上安装单点 QES_PERMISSION_BIND，而由 updateAdminToolButton
    // 按「任一子权限可用」计算显隐，避免只授予用户管理时入口仍被隐藏。
    PermissionPoint adminPoint;
    adminPoint.permissionKey = QStringLiteral("permission.admin");
    adminPoint.permissionPointName = QStringLiteral("权限管理");
    adminPoint.permissionType = PermissionType::Button;
    adminPoint.parentKey = QString::fromLatin1(kOwnerName);
    adminPoint.description = QStringLiteral("打开权限管理界面");
    Permission::PermissionRegistry::instance().registerPoint(adminPoint);
    PermissionManager::instance()->notifyPermissionPointsChanged();

    struct AdminPage {
        const char* key;
        const char* name;
        const char* description;
    };
    const AdminPage pages[] = {
        { "permission.user.manage", "用户管理", "管理用户账号" },
        { "permission.role.manage", "角色管理", "管理角色及授权" },
        { "permission.point.manage", "权限点管理", "浏览已注册权限点" },
        { "permission.bypass.manage", "权限开关", "切换权限加载状态" },
    };
    for (const AdminPage& page : pages) {
        PermissionPoint point;
        point.permissionKey = QString::fromLatin1(page.key);
        point.permissionPointName = QString::fromUtf8(page.name);
        point.permissionType = PermissionType::Button;
        point.parentKey = QStringLiteral("permission.admin");
        point.description = QString::fromUtf8(page.description);
        Permission::PermissionRegistry::instance().registerPoint(point);
    }
    PermissionManager::instance()->notifyPermissionPointsChanged();

    PermissionManager* mgr = PermissionManager::instance();
    QObject::connect(mgr, &PermissionManager::activeChanged,
                     this, [this](bool) { updateAdminToolButton(); });
    QObject::connect(mgr, &PermissionManager::bypassChanged,
                     this, [this](bool) { updateAdminToolButton(); });
    QObject::connect(mgr, &PermissionManager::dataChanged,
                     this, [this](const QString&) { updateAdminToolButton(); });
    QObject::connect(mgr, &PermissionManager::ready,
                     this, [this](const QString&) { updateAdminToolButton(); });
    updateAdminToolButton();
}

void PermissionClient::updateAdminToolButton()
{
    if (!m_adminBtn)
        return;
    static const char* const keys[] = {
        "permission.user.manage", "permission.role.manage",
        "permission.point.manage", "permission.bypass.manage",
    };
    PermissionManager* mgr = PermissionManager::instance();
    bool allowed = mgr->isBypassed();
    if (!allowed && mgr->isActive()) {
        for (const char* key : keys) {
            if (mgr->hasPermission(QString::fromLatin1(key))) {
                allowed = true;
                break;
            }
        }
    }
    // TitleBar 工具目录读取此属性控制整行显隐。
    m_adminBtn->setProperty("qesPermissionAllowed", allowed);
    m_adminBtn->setVisible(allowed);
}

void PermissionClient::removeAdminToolButton()
{
    if (!m_adminBtn) {
        return;
    }
    if (QES::frameless::TitleBarProvider* provider =
            QES::frameless::TitleBarProvider::instance()) {
        if (provider->titleBar()) {
            provider->titleBar()->removeByOwner(QString::fromLatin1(kOwnerName));
        }
    }
    m_adminBtn = nullptr;
}

bool PermissionClient::eventFilter(QObject* watched, QEvent* event)
{
    if (m_login && watched == m_login->widget() && event
            && event->type() == QEvent::Close) {
        onLoginCanceled();
    }
    return QObject::eventFilter(watched, event);
}

// 登录成功后：把用户名写入工具目录根节点、挂上权限管理入口，
// 放开主界面准入并请求显示；最后延迟隐藏登录窗（避免 quitOnLastWindowClosed 误退出）。
void PermissionClient::onLoginSucceeded()
{
    // 0. 根节点标题切为当前用户名，并挂上「权限管理」入口
    syncToolTreeRoot();
    installAdminToolButton();
    // 1. 放开主界面准入（设置显示方式）
    QesApp->setMainWindowAccess(true);
    // 2. 请求 UIFramework 显示主界面：复用既有 showMode 事件，
    //    最终由 AppListener::showMode() -> QesApp->showMode() 执行显示
    post_showMode(nullptr);
    // 3. 隐藏登录窗延后一轮：主线程总线的 showMode 事件是排队派发的，
    //    若这里同步 hide()，会出现"最后一个可见顶层窗口消失"的瞬间，
    //    Qt 的 quitOnLastWindowClosed 会把应用直接退出。延后到下一轮
    //    事件循环，并兜底确认主界面确实可见后再 hide。
    QTimer::singleShot(0, this, [this]() {
        if (m_login) {
            m_login->clear();
            m_login->hide();
        }
    });
}

void PermissionClient::onLoggedOut()
{
    // 先让登录窗可见，再收回准入并隐藏主界面，顺序与登录时相反
    if (m_login) {
        m_login->clear();
        m_login->show();
    }
    if (m_admin) {
        m_admin->hide();
    }
    removeAdminToolButton();
    syncToolTreeRoot();
    QesApp->setMainWindowAccess(false);
    QesApp->hide();
}

void PermissionClient::onLoginCanceled()
{
    if (m_exiting)
        return;
    m_exiting = true;
    QES::Application::quit();
}

void PermissionClient::showLogin()
{ if (m_login) m_login->show(); }

void PermissionClient::showAdminCenter(int page)
{
    if (!m_admin) {
        return;
    }
    // 入口只在至少一个子页面有权限时可见；这里再做一次 fail-closed 校验，
    // 避免代码直接调用时绕过入口显隐。
    if (!m_adminBtn || !m_adminBtn->property("qesPermissionAllowed").toBool())
        return;
    refreshBypassPage();
    m_admin->setCurrentPage(page);
    m_admin->show();
    PermissionManager::instance()->refresh();
}
