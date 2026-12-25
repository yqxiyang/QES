#include "DefaultAdminCenterWidget.h"

#include "DefaultBypassSwitchWidget.h"
#include "IPermissionWidgets.h"

#include <FramelessDialog.h>
#include <FramelessWindowOptions.h>

#include <QHBoxLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>
DefaultAdminCenterWidget::DefaultAdminCenterWidget(QObject* parent)
    : QObject(parent)
{
    PermissionWidgetFactory* factory = PermissionWidgetFactory::instance();

    QWidget* content = new QWidget();
    content->setObjectName(QStringLiteral("QESPermissionAdminCenter"));

    m_nav = new QListWidget(content);
    m_nav->setObjectName(QStringLiteral("QESPermissionNavList"));
    m_nav->setSelectionMode(QAbstractItemView::SingleSelection);
    m_nav->setMinimumWidth(140);
    m_nav->setMaximumWidth(180);

    m_stack = new QStackedWidget(content);

    // 导航项与页面成对加入：某页创建失败时两者都不加，保证行号与页号一致
    auto addPage = [this](const QString& title, QWidget* view) {
        if (!view) return;
        m_nav->addItem(new QListWidgetItem(title));
        m_stack->addWidget(view);
    };

    m_users = factory->createUserManagerWidget();
    addPage(QStringLiteral("用户管理"), m_users ? m_users->widget() : nullptr);

    m_roles = factory->createRoleManagerWidget();
    addPage(QStringLiteral("角色管理"), m_roles ? m_roles->widget() : nullptr);

    m_points = factory->createPermissionPointWidget();
    addPage(QStringLiteral("权限点管理"), m_points ? m_points->widget() : nullptr);

    m_bypass = new DefaultBypassSwitchWidget(content);
    addPage(QStringLiteral("权限开关"), m_bypass);

    QHBoxLayout* body = new QHBoxLayout(content);
    body->setContentsMargins(10, 10, 10, 10);
    body->setSpacing(10);
    body->addWidget(m_nav, 0);
    body->addWidget(m_stack, 1);

    // 用 FramelessDialog 包成无边框工具窗：标题栏/拖拽/缩放/皮肤 QSS 全由 Frameless 提供；
    // 关闭后仅隐藏外壳（可再次弹出），由析构函数负责释放。
    QES::frameless::FramelessWindowOptions opt;
    opt.resizable      = true;
    opt.minimizable    = false;
    opt.maximizable    = false;
    opt.resizeBorder   = 6;
    opt.titleBarHeight = 32;
    opt.title          = QStringLiteral("权限管理");
    m_shell = new QES::frameless::FramelessDialog(nullptr, opt);
    m_shell->setContent(content);   // content 移交外壳所有

    connect(m_nav, &QListWidget::currentRowChanged,
            this, &DefaultAdminCenterWidget::setCurrentPage);
    m_nav->setCurrentRow(0);
    m_nav->currentRowChanged(0);
}

DefaultAdminCenterWidget::~DefaultAdminCenterWidget()
{
    // 子界面包装对象先释放，外壳再连同内容控件（含权限开关页）一起销毁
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
{ if (m_shell) m_shell->exec(); }

void DefaultAdminCenterWidget::hide()
{ if (m_shell) m_shell->hide(); }

void DefaultAdminCenterWidget::setCurrentPage(int index)
{
    if (m_stack && index >= 0 && index < m_stack->count())
        m_stack->setCurrentIndex(index);
}
