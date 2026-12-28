#include "SettingsListener.h"

#include "AppWindow.h"
#include "TitleBar.h"
#include "TitleBarProvider.h"

#include <FramelessDialog.h>
#include <PermissionGuard.h>
#include <PermissionRegistry.h>
#include <QESCore/Log.h>
#include <QESCore/RuntimeConfig.h>
#include <TrayManager.h>

#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QIcon>
#include <QLabel>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

// 权限树父节点名即插件名，勾选该节点可整组授权下面所有权限点
QES_REGISTER_PERMISSION_GROUP("SettingsPlugin", "SettingsPlugin",
                              "设置插件权限分组")

//////////////////////////////////////////////////////////////////////////
// 内置"通用"设置页

QWidget* GeneralPageFactory::create(QWidget* parent)
{
    QWidget* page = new QWidget(parent);

    QFormLayout* form = new QFormLayout(page);
    form->setContentsMargins(12, 12, 12, 12);
    form->setSpacing(8);

    form->addRow(QStringLiteral("运行根目录"),
                 new QLabel(QES::RuntimeConfig::runtimeRoot(), page));
    form->addRow(QStringLiteral("程序目录"),
                 new QLabel(QCoreApplication::applicationDirPath(), page));
    form->addRow(QStringLiteral("Qt 版本"),
                 new QLabel(QString::fromLatin1(qVersion()), page));
    return page;
}

QString GeneralPageFactory::className() const
{
    return QStringLiteral("GeneralPage");
}

//////////////////////////////////////////////////////////////////////////
// 界面装配

namespace {
void openSettingsHandler(void* context)
{
    SettingsListener* self = static_cast<SettingsListener*>(context);
    if (self) {
        self->openSettings();
    }
}
}

SettingsListener::SettingsListener(QObject* parent)
    : QObject(parent)
    , m_button(nullptr)
{
}

SettingsListener::~SettingsListener()
{
    // 插件卸载时回收自己注册的设置页
    QES::settings::SettingsRegistry::instance()->removeByOwner(ownerName());
}

void SettingsListener::onWindowReady(QES::ui::AppWindow& shell)
{
    Q_UNUSED(shell);

    QES::frameless::TitleBarProvider* provider = QES::frameless::TitleBarProvider::instance();
    if (!provider || !provider->titleBar()) {
        QES_LOGW("SettingsPlugin: 无边框标题栏不可用（Frameless 未加载），设置按钮未创建");
        return;
    }

    m_button = new QToolButton();
    m_button->setObjectName(QStringLiteral("QESSettingsButton"));
    m_button->setText(QStringLiteral("设置"));
    m_button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_button->setToolTip(param<QString>("buttonToolTip", QStringLiteral("设置")));
    // 图标由当前皮肤 QSS 的 qproperty-icon 提供（切换主题自动换图）
    m_button->setIconSize(QSize(16, 16));
    m_button->setAutoRaise(true);
    m_button->setFocusPolicy(Qt::NoFocus);
    m_button->setFixedHeight(28);
    m_button->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    connect(m_button, &QToolButton::clicked, this, &SettingsListener::openSettings);

    QES::ui::ActionDesc dec;
    dec.id = QStringLiteral("tray.settings");
    dec.handler = &SettingsListener::open;

    dec.text    = QStringLiteral("设置");
    dec.context = this;
    shell.tray()->createAction(dec);

    shell.tray()->addAction(dec.id);

    // 放在右侧区：与换肤按钮相邻（右侧区从右向左生长，后加入的在左）
    QES::frameless::ToolWidgetDesc tool;
    tool.button = m_button;
    tool.owner  = ownerName();
    tool.id     = QStringLiteral("settings.open");
    tool.order  = 100;
    provider->titleBar()->addToolWidget(tool);
    // 声明权限点 settings.open 并绑定按钮显隐：父节点为插件名
    QES_PERMISSION_BIND(m_button, "settings.open", "设置",
                        PermissionType::Button, "SettingsPlugin",
                        "打开设置对话框");

    QES_LOGD("SettingsPlugin: 设置按钮已就位, 已注册设置页=%d",
             QES::settings::SettingsRegistry::instance()->pages().size());
}

void SettingsListener::openSettings()
{
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();

    QES::frameless::FramelessDialog dialog(shell);
    dialog.setObjectName(QStringLiteral("QESSettingsDialog"));
    dialog.setWindowTitle(param<QString>("dialogTitle", QStringLiteral("设置")));
    const QVariantList size = param<QVariantList>("dialogSize");
    if (size.size() == 2) {
        dialog.resize(size.at(0).toInt(), size.at(1).toInt());
    } else {
        dialog.resize(760, 520);
    }

    QWidget ctx(&dialog);

    QVBoxLayout* layout = new QVBoxLayout(&ctx);
    layout->setContentsMargins(8, 8, 8, 8);

    QTabWidget* tabs = new QTabWidget(&ctx);
    tabs->setObjectName(QStringLiteral("QESSettingsTabs"));
    layout->addWidget(tabs, 1);

    // 每次打开都重新取一遍：插件注册/注销后无需重启
    const QList<QES::settings::SettingsPageDesc> pages =
        QES::settings::SettingsRegistry::instance()->pages();
    for (int i = 0; i < pages.size(); ++i) {
        const QES::settings::SettingsPageDesc& page = pages.at(i);
        QWidget* content = page.factory ? page.factory->create(tabs) : nullptr;
        if (!content) {
            QES_LOGW("SettingsPlugin: 设置页创建失败, id=%s", page.id.toUtf8().constData());
            continue;
        }
        QIcon icon;
        if (!page.iconPath.isEmpty()) {
            icon = QIcon(page.iconPath);
        }
        tabs->addTab(content, icon, page.title);
    }
    if (tabs->count() == 0) {
        QLabel* empty = new QLabel(QStringLiteral("暂无插件注册设置项"), tabs);
        empty->setAlignment(Qt::AlignCenter);
        tabs->addTab(empty, QStringLiteral("设置"));
    }

//    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
//    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
//    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
//    layout->addWidget(buttons);
    dialog.setContent(&ctx);

    QES_LOGD("SettingsPlugin: 打开设置, 页数=%d", tabs->count());
    dialog.exec();
}

void SettingsListener::open(void *ctx)
{
    Q_UNUSED(ctx)
    openSettings();
}
