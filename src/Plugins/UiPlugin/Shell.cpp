#include "Shell.h"

#include "ActionManager.h"
#include "DockManager.h"
#include "ShellListener.h"

#include <QAction>
#include <QDebug>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>

#include <algorithm>

namespace QES {
namespace ui {

namespace {

Shell* g_shell = nullptr;

bool actionLessThan(const QPair<ActionDesc, QString>& lhs,
                    const QPair<ActionDesc, QString>& rhs)
{
    return lhs.first.order < rhs.first.order;
}

bool categoryLessThan(const ActionCategory& lhs, const ActionCategory& rhs)
{
    return lhs.order < rhs.order;
}

QAction* createAction(const ActionDesc& desc, QObject* owner)
{
    QAction* action = new QAction(desc.text, owner);
    action->setObjectName(desc.id);

    if (!desc.iconPath.isEmpty()) {
        action->setIcon(QIcon(desc.iconPath));
    }
    if (!desc.shortcut.isEmpty()) {
        action->setShortcut(QKeySequence(desc.shortcut));
    }
    action->setCheckable(desc.checkable);

    if (desc.handler) {
        const ActionDesc captured = desc;
        QObject::connect(action, &QAction::triggered, owner, [captured]() {
            captured.handler(captured.context);
        });
    }
    return action;
}

} // namespace

Shell::Shell(QWidget* parent)
    : QMainWindow(parent)
    , m_actions(new ActionManager(this))
    , m_docks(new DockManager(this))
    , m_tabs(new QTabWidget(this))
{
    setObjectName(QStringLiteral("QESShell"));
    setWindowTitle(QStringLiteral("QES"));
    resize(1280, 800);

    m_tabs->setTabsClosable(false);
    m_tabs->setDocumentMode(true);
    setCentralWidget(m_tabs);

    rebuild();
}

Shell::~Shell()
{
    for (int i = 0; i < m_listeners.size(); ++i) {
        if (m_listeners.at(i)) {
            m_listeners.at(i)->onShellClosing(*this);
        }
    }
    m_listeners.clear();

    delete m_docks;
    delete m_actions;
}

bool Shell::addListener(ShellListener* listener)
{
    if (!listener || m_listeners.contains(listener)) {
        return false;
    }

    m_listeners.append(listener);

    // Shell 已存在即视为就绪：直接回调，插件无需关心加载顺序
    listener->onShellReady(*this);
    return true;
}

bool Shell::removeListener(ShellListener* listener)
{
    const int index = m_listeners.indexOf(listener);
    if (index < 0) {
        return false;
    }
    m_listeners.removeAt(index);
    return true;
}

ShellListener::~ShellListener()
{
}

void ShellListener::onShellClosing(Shell& shell)
{
    Q_UNUSED(shell);
}

Shell* Shell::instance()
{
    if (!g_shell) {
        g_shell = new Shell();
    }
    return g_shell;
}

void Shell::destroyShell()
{
    delete g_shell;
    g_shell = nullptr;
}

ActionManager* Shell::actions() const
{
    return m_actions;
}

DockManager* Shell::docks() const
{
    return m_docks;
}

bool Shell::addPage(const QString& id, const QString& title, ViewFactory* factory)
{
    if (!factory) {
        return false;
    }

    QWidget* view = factory->create(m_tabs);
    if (!view) {
        qWarning() << "Shell::addPage 视图创建失败:" << id;
        return false;
    }
    view->setObjectName(id);
    m_tabs->addTab(view, title);
    m_tabs->setCurrentWidget(view);
    return true;
}

void Shell::setStatusText(const QString& text)
{
    statusBar()->showMessage(text);
}

void Shell::rebuild()
{
    if (!m_actions) {
        return;
    }

    // 菜单栏：整体替换，旧栏由 QMainWindow 负责销毁
    QMenuBar* bar = new QMenuBar(this);
    setMenuBar(bar);

    // 工具条：逐个摘除后销毁
    for (int i = 0; i < m_toolbars.size(); ++i) {
        removeToolBar(m_toolbars.at(i));
        delete m_toolbars.at(i);
    }
    m_toolbars.clear();

    QList<ActionCategory> categories = m_actions->categories();
    std::sort(categories.begin(), categories.end(), categoryLessThan);

    for (int i = 0; i < categories.size(); ++i) {
        const ActionCategory& category = categories.at(i);

        QList<QPair<ActionDesc, QString> > actions = category.actions;
        std::sort(actions.begin(), actions.end(), actionLessThan);

        const QString title = category.title.isEmpty() ? category.id : category.title;

        if (category.place & PlaceMenu) {
            QMenu* menu = bar->addMenu(title);
            for (int j = 0; j < actions.size(); ++j) {
                menu->addAction(createAction(actions.at(j).first, menu));
            }
        }

        if (category.place & PlaceToolBar) {
            QToolBar* toolBar = addToolBar(title);
            toolBar->setObjectName(category.id);
            for (int j = 0; j < actions.size(); ++j) {
                toolBar->addAction(createAction(actions.at(j).first, toolBar));
            }
            m_toolbars.append(toolBar);
        }
    }
}

} // namespace ui
} // namespace QES
