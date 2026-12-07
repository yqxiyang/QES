#include "UiDemoPlugin.h"

#include "ActionManager.h"
#include "Shell.h"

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
        "页签内容、菜单和工具条都由 UiDemo 插件通过 ShellListener 注册，\n"
        "Shell 本身不含任何业务代码，插件也不继承任何 UI 基类。"));
    return view;
}

void onHelloAction(void* context)
{
    static_cast<UiDemoPlugin*>(context)->sayHello();
}

void onOpenPageAction(void* context)
{
    QES::ui::Shell* shell = QES::ui::Shell::instance();
    if (!shell || !context) {
        return;
    }

    // 工厂由监听器持有，生命周期覆盖整次装配
    DemoUiListener* listener = static_cast<DemoUiListener*>(context);
    shell->addPage(QStringLiteral("demo.page.view"),
                   QStringLiteral("示例页"),
                   listener->pageFactory());
}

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

void DemoUiListener::onShellReady(QES::ui::Shell& shell)
{
    QES::ui::ActionManager* actions = shell.actions();

    actions->addCategory(QStringLiteral("demo.category"),
                         QStringLiteral("示例"),
                         QES::ui::PlaceMenu | QES::ui::PlaceToolBar,
                         50);

    QES::ui::ActionDesc hello;
    hello.id       = QStringLiteral("demo.hello");
    hello.text     = QStringLiteral("打招呼");
    hello.shortcut = QStringLiteral("Ctrl+H");
    hello.order    = 10;
    hello.handler  = &onHelloAction;
    hello.context  = m_plugin;
    actions->addAction(QStringLiteral("demo.category"), hello, ownerName());

    QES::ui::ActionDesc openPage;
    openPage.id       = QStringLiteral("demo.page");
    openPage.text     = QStringLiteral("打开示例页");
    openPage.shortcut = QStringLiteral("Ctrl+Shift+P");
    openPage.order    = 20;
    openPage.handler  = &onOpenPageAction;
    openPage.context  = this;
    actions->addAction(QStringLiteral("demo.category"), openPage, ownerName());

    shell.docks()->addDock(QStringLiteral("demo.dock"),
                           QStringLiteral("示例面板"),
                           &m_dockFactory,
                           10,
                           QES::ui::DockRight,
                           ownerName());

    shell.setStatusText(QStringLiteral("示例插件已加载"));
}

void DemoUiListener::onShellClosing(QES::ui::Shell& shell)
{
    shell.actions()->removeActionsByOwner(ownerName());
    shell.docks()->removeDocksByOwner(ownerName());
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
    // 拿到主界面并注册监听器；Shell 可能已经创建，也可能由本调用创建
    QES::ui::Shell* shell = QES::ui::Shell::instance();
    if (shell) {
        shell->addListener(m_listener);
    }
}

bool UiDemoPlugin::closed()
{
    QES::ui::Shell* shell = QES::ui::Shell::instance();
    if (shell) {
        const QString owner = QString::fromLatin1(metaObject()->className());
        shell->removeListener(m_listener);
        shell->actions()->removeActionsByOwner(owner);
        shell->docks()->removeDocksByOwner(owner);
    }
    return QES::Plugin::closed();
}

void UiDemoPlugin::sayHello()
{
    QMessageBox::information(QES::ui::Shell::instance(),
                             QStringLiteral("示例插件"),
                             QStringLiteral("你好，这是由界面插件提供的动作。"));
}
