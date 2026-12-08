#include "UiDemoPlugin.h"

#include "ActionManager.h"
#include "CentralManager.h"
#include "DockManager.h"
#include "MenuManager.h"
#include "AppWindow.h"
#include "StatusBarManager.h"
#include "ToolBarManager.h"
#include "UiManager.h"

#include "DemoPanel.h"

#include <QDebug>
#include <QMessageBox>
#include <QTextEdit>
#include <QWidget>

namespace {

QWidget* createPage(QWidget* parent)
{
    QTextEdit* view = new QTextEdit(parent);
    view->setReadOnly(true);
    view->setPlainText(QStringLiteral(
        "这是一个由界面插件动态打开的中央页签。\n"
        "页签内容、菜单和工具条都由 UiDemo 插件通过 AppWindowListener 注册，\n"
        "AppWindow 本身不含任何业务代码，插件也不继承任何 UI 基类。"));
    return view;
}

void onHelloAction(void* context)
{
    static_cast<UiDemoPlugin*>(context)->sayHello();
}

void onOpenPageAction(void* context)
{
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();
    if (!shell || !context) {
        return;
    }

    // 工厂由监听器持有，生命周期覆盖整次装配；重复打开只会激活已有页签
    DemoUiListener* listener = static_cast<DemoUiListener*>(context);
    shell->central()->openPage(QStringLiteral("demo.page.view"),
                               QStringLiteral("示例页"),
                               listener->pageFactory(),
                               listener->ownerName());
}

/// 开闭验证：外部 UiManager 子类（托盘/无边框等同模式），UiFrameworkPlugin 零修改接入
class DemoCustomManager : public QES::ui::UiManager
{
public:
    DemoCustomManager()
        : UiManager(QStringLiteral("demo.custom"))
    {
    }

    ~DemoCustomManager() Q_DECL_OVERRIDE
    {
        qDebug() << "DemoCustomManager 已随 removeByOwner 回收";
    }

    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE
    {
        Q_UNUSED(owner);
    }
};

} // namespace

//////////////////////////////////////////////////////////////////////////
// 视图工厂

QWidget* DemoDockFactory::create(QWidget* parent)
{
    return new DemoPanel(parent);
}

QString DemoDockFactory::className() const
{
    return QStringLiteral("DemoPanel");
}

QWidget* DemoPageFactory::create(QWidget* parent)
{
    return createPage(parent);
}

QString DemoPageFactory::className() const
{
    return QStringLiteral("DemoPage");
}

//////////////////////////////////////////////////////////////////////////
// 界面监听器

DemoUiListener::DemoUiListener(QObject* plugin)
    : m_plugin(plugin)
{
}

DemoUiListener::~DemoUiListener()
{
}

QString DemoUiListener::ownerName() const
{
    return m_plugin ? QString::fromLatin1(m_plugin->metaObject()->className())
                    : QStringLiteral("UiDemo");
}

QES::ui::ViewFactory* DemoUiListener::pageFactory()
{
    return &m_pageFactory;
}

void DemoUiListener::onWindowReady(QES::ui::AppWindow& shell)
{
    // 1. 动作直注册到仓库（菜单与工具条共享同一份 QAction）
    QES::ui::ActionDesc hello;
    hello.id       = QStringLiteral("demo.hello");
    hello.text     = QStringLiteral("打招呼");
    hello.shortcut = QStringLiteral("Ctrl+H");
    hello.handler  = &onHelloAction;
    hello.context  = m_plugin;
    shell.actions()->addAction(hello, ownerName());

    QES::ui::ActionDesc openPage;
    openPage.id       = QStringLiteral("demo.page");
    openPage.text     = QStringLiteral("打开示例页");
    openPage.shortcut = QStringLiteral("Ctrl+Shift+P");
    openPage.handler  = &onOpenPageAction;
    openPage.context  = this;
    shell.actions()->addAction(openPage, ownerName());

    // 2. 菜单栏：菜单 + 动作引用
    shell.menus()->addMenu(QStringLiteral("demo.menu"),
                           QStringLiteral("示例"),
                           50,
                           QString(),
                           ownerName());
    shell.menus()->addAction(QStringLiteral("demo.menu"),
                             QStringLiteral("demo.hello"), 10, ownerName());
    shell.menus()->addAction(QStringLiteral("demo.menu"),
                             QStringLiteral("demo.page"), 20, ownerName());

    // 3. 工具条：引用同一批动作 id，状态与菜单天然同步
    shell.toolBars()->addToolBar(QStringLiteral("demo.toolbar"),
                                 QStringLiteral("示例"),
                                 Qt::TopToolBarArea,
                                 50,
                                 ownerName());
    shell.toolBars()->addAction(QStringLiteral("demo.toolbar"),
                                QStringLiteral("demo.hello"), 10, ownerName());
    shell.toolBars()->addAction(QStringLiteral("demo.toolbar"),
                                QStringLiteral("demo.page"), 20, ownerName());

    // 4. 停靠面板与状态栏
    shell.docks()->addDock(QStringLiteral("demo.dock"),
                           QStringLiteral("示例面板"),
                           &m_dockFactory,
                           10,
                           QES::ui::DockRight,
                           ownerName());

    shell.statusBarManager()->showMessage(QStringLiteral("示例插件已加载"), 3000);

    // 开闭验证：注册外部 manager 并立即按 id 取回；卸载时由 removeByOwner 连带回收
    if (shell.addManager(new DemoCustomManager(), ownerName())) {
        QES::ui::UiManager* custom = shell.manager(QStringLiteral("demo.custom"));
        qDebug() << "外部 manager 注册/查询:" << (custom ? QStringLiteral("OK") : QStringLiteral("FAIL"));
    }
}

void DemoUiListener::onWindowClosing(QES::ui::AppWindow& shell)
{
    // 一键回收本插件的全部界面资源（页签/停靠/菜单/工具条/动作/状态栏控件/外部manager）
    shell.removeByOwner(ownerName());
}

//////////////////////////////////////////////////////////////////////////
// 插件本体

UiDemoPlugin::UiDemoPlugin(QObject* parent)
    : QES::Plugin(parent)
    , m_listener(new DemoUiListener(this))
{
    qDebug() << Q_FUNC_INFO;
}

UiDemoPlugin::~UiDemoPlugin()
{
    delete m_listener;
    m_listener = nullptr;
}

void UiDemoPlugin::init()
{
    // 拿到主界面并注册监听器；AppWindow 可能已经创建，也可能由本调用创建
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();
    if (shell) {
        shell->addListener(m_listener);
    }
}

bool UiDemoPlugin::closed()
{
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();
    if (shell) {
        shell->removeListener(m_listener);
        shell->removeByOwner(QString::fromLatin1(metaObject()->className()));
    }
    return QES::Plugin::closed();
}

void UiDemoPlugin::sayHello()
{
    QMessageBox::information(QES::ui::AppWindow::instance(),
                             QStringLiteral("示例插件"),
                             QStringLiteral("你好，这是由界面插件提供的动作。"));
}
