#include "DefaultAdminCenterWidget.h"

#include "DefaultBypassSwitchWidget.h"
#include "IPermissionWidgets.h"

#include <PermissionManager.h>

#include <FramelessDialog.h>
#include <FramelessWindowOptions.h>

#include <QHBoxLayout>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

namespace {
const char* const kPageKeys[4] = {
    "permission.user.manage",
    "permission.role.manage",
    "permission.point.manage",
    "permission.bypass.manage",
};
const char* const kPageNames[4] = {
    "用户管理", "角色管理", "权限点管理", "权限开关",
};
}

DefaultAdminCenterWidget::DefaultAdminCenterWidget(QObject* parent)
    : QObject(parent)
{
    PermissionWidgetFactory* factory = PermissionWidgetFactory::instance();

    QWidget* content = new QWidget();
    content->setObjectName(QStringLiteral("QESPermissionAdminCenter"));

    m_nav = new QTreeWidget(content);
    m_nav->setObjectName(QStringLiteral("QESPermissionNavTree"));
    m_nav->setHeaderHidden(true);
    m_nav->setMinimumWidth(160);
    m_nav->setMaximumWidth(200);
    m_nav->setSelectionMode(QAbstractItemView::SingleSelection);
    m_nav->setFocusPolicy(Qt::NoFocus);

    // 「权限管理」是入口按钮的逻辑父节点，本身不切换页面。
    m_root = new QTreeWidgetItem(m_nav, QStringList() << QStringLiteral("权限管理"));
    m_root->setFlags(Qt::ItemIsEnabled);
    m_root->setExpanded(true);

    m_stack = new QStackedWidget(content);

    m_users = factory->createUserManagerWidget();
    m_stack->addWidget(m_users ? m_users->widget() : new QWidget(m_stack));

    m_roles = factory->createRoleManagerWidget();
    m_stack->addWidget(m_roles ? m_roles->widget() : new QWidget(m_stack));

    m_points = factory->createPermissionPointWidget();
    m_stack->addWidget(m_points ? m_points->widget() : new QWidget(m_stack));

    m_bypass = new DefaultBypassSwitchWidget(content);
    m_stack->addWidget(m_bypass);

    // 子导航项与固定页号一一对应；refreshAccess 只过滤显隐，不改变页号。
    for (int i = 0; i < 4; ++i) {
        m_items[i] = new QTreeWidgetItem(m_root, QStringList()
                                         << QString::fromUtf8(kPageNames[i]));
        m_items[i]->setData(0, Qt::UserRole, i);
        m_items[i]->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    }

    QHBoxLayout* body = new QHBoxLayout(content);
    body->setContentsMargins(10, 10, 10, 10);
    body->setSpacing(10);
    body->addWidget(m_nav, 0);
    body->addWidget(m_stack, 1);

    QES::frameless::FramelessWindowOptions opt;
    opt.resizable      = true;
    opt.minimizable    = false;
    opt.maximizable    = false;
    opt.resizeBorder   = 6;
    opt.titleBarHeight = 32;
    opt.title          = QStringLiteral("权限管理");
    m_shell = new QES::frameless::FramelessDialog(nullptr, opt);
    m_shell->setContent(content);

    connect(m_nav, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* current, QTreeWidgetItem*) {
        if (!current || current == m_root || current->isHidden())
            return;
        const int page = current->data(0, Qt::UserRole).toInt();
        if (canAccessPage(page))
            m_stack->setCurrentIndex(page);
    });

    PermissionManager* mgr = PermissionManager::instance();
    connect(mgr, &PermissionManager::activeChanged, this,
            [this](bool) { refreshAccess(); });
    connect(mgr, &PermissionManager::bypassChanged, this,
            [this](bool) { refreshAccess(); });
    connect(mgr, &PermissionManager::dataChanged, this,
            [this](const QString&) { refreshAccess(); });
    connect(mgr, &PermissionManager::ready, this,
            [this](const QString&) { refreshAccess(); });
    refreshAccess();
}

DefaultAdminCenterWidget::~DefaultAdminCenterWidget()
{
    delete m_users;
    delete m_roles;
    delete m_points;
    m_users  = nullptr;
    m_roles  = nullptr;
    m_points = nullptr;
    m_bypass = nullptr;
    delete m_shell;
    m_shell = nullptr;
}

void DefaultAdminCenterWidget::show()
{
    refreshAccess();
    if (m_shell)
        m_shell->exec();
}

void DefaultAdminCenterWidget::hide()
{ if (m_shell) m_shell->hide(); }

bool DefaultAdminCenterWidget::canAccessPage(int index) const
{
    if (index < 0 || index >= 4)
        return false;
    PermissionManager* mgr = PermissionManager::instance();
    return mgr->isBypassed()
            || (mgr->isActive()
                && mgr->hasPermission(QString::fromLatin1(kPageKeys[index])));
}

int DefaultAdminCenterWidget::firstAccessiblePage() const
{
    for (int i = 0; i < 4; ++i) {
        if (canAccessPage(i))
            return i;
    }
    return -1;
}

void DefaultAdminCenterWidget::refreshAccess()
{
    int first = -1;
    int visibleCount = 0;
    for (int i = 0; i < 4; ++i) {
        const bool allowed = canAccessPage(i);
        m_items[i]->setHidden(!allowed);
        if (allowed) {
            if (first < 0)
                first = i;
            ++visibleCount;
        }
    }

    QTreeWidgetItem* current = m_nav->currentItem();
    int page = -1;
    if (current && current != m_root && !current->isHidden())
        page = current->data(0, Qt::UserRole).toInt();
    if (!canAccessPage(page))
        page = first;

    if (page >= 0) {
        m_stack->setCurrentIndex(page);
        m_nav->setCurrentItem(m_items[page]);
    } else {
        // 无任何子权限时不应打开；隐藏旧页面，避免撤回权限后仍显示内容。
        m_stack->setVisible(false);
        m_nav->clearSelection();
        return;
    }
    m_stack->setVisible(visibleCount > 0);
}

void DefaultAdminCenterWidget::setCurrentPage(int index)
{
    refreshAccess();
    if (!canAccessPage(index)) {
        index = firstAccessiblePage();
    }
    if (index >= 0) {
        m_stack->setCurrentIndex(index);
        m_nav->setCurrentItem(m_items[index]);
    }
}
