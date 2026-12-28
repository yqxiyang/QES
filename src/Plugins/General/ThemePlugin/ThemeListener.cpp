#include "ThemeListener.h"

#include "AppWindow.h"
#include "TitleBar.h"
#include "TitleBarProvider.h"

#include <PermissionGuard.h>
#include <PermissionRegistry.h>
#include <QESCore/Log.h>
#include <QESCore/RuntimeConfig.h>
#include <QESCore/StyleCatalog.h>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QToolButton>

// 权限树父节点名即插件名，勾选该节点可整组授权下面所有权限点
QES_REGISTER_PERMISSION_GROUP("ThemePlugin", "ThemePlugin",
                              "换肤插件权限分组")

namespace {
const char* const kStyleNone = "none";



/// 把编译进二进制的皮肤资源（qrc 前缀 /style）递归释放到运行目录。
/// 返回实际写入数；内容相同则跳过，避免每次启动都触发文件变更。
void deployStyleResources(const QDir& src, const QString& dstPath, int& written)
{
    const QFileInfoList entries =
        src.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo& e : entries) {
        const QString target = QDir(dstPath).filePath(e.fileName());
        if (e.isDir()) {
            if (QDir().mkpath(target)) {
                deployStyleResources(QDir(e.filePath()), target, written);
            }
            continue;
        }
        QFile in(e.filePath());
        if (!in.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QByteArray data = in.readAll();
        QFile out(target);
        if (out.exists() && out.open(QIODevice::ReadOnly)) {
            const bool same = (out.readAll() == data);
            out.close();
            if (same) {
                continue;
            }
        }
        if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            out.write(data);
            ++written;
        }
    }
}

/// 启动时把皮肤包补齐到 <运行根>/style：Launcher.exe 可指定任意 workspace，
/// 构建期拷贝覆盖不到，故在运行时按 RuntimeConfig::runtimeRoot() 定位。
int installStyleResources(const QString& styleDir)
{
    const QDir src(QStringLiteral(":/style"));
    if (!src.exists()) {
        return 0;
    }
    if (!QDir().mkpath(styleDir)) {
        QES_LOGW("qss res: cannot create style dir %s", styleDir.toUtf8().constData());
        return 0;
    }
    int written = 0;
    deployStyleResources(src, styleDir, written);
    return written;
}



}





ThemeListener::ThemeListener(QObject* parent)
    : QObject(parent)
    , m_button(nullptr)
    , m_menu(nullptr)
{
    const QString style = QES::RuntimeConfig::getInstance()->styleFile();
    m_current = style.trimmed().isEmpty() ? QString::fromLatin1(kStyleNone) : style;
}

ThemeListener::~ThemeListener()
{
    // 先停事件入口，再让成员随析构释放
    shutdown();
}

void ThemeListener::onWindowReady(QES::ui::AppWindow& shell)
{
    Q_UNUSED(shell);

    QES::frameless::TitleBarProvider* provider = QES::frameless::TitleBarProvider::instance();
    if (!provider || !provider->titleBar()) {
        QES_LOGW("ThemePlugin: 无边框标题栏不可用（Frameless 未加载），换肤按钮未创建");
        return;
    }

    m_button = new QToolButton();
    m_button->setObjectName(QStringLiteral("QESThemeButton"));
    m_button->setText(QStringLiteral("切换皮肤"));
    m_button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_button->setToolTip(param<QString>("buttonToolTip", QStringLiteral("切换皮肤")));
    // 图标由当前皮肤 QSS 的 qproperty-icon 提供（切换主题自动换图）
    m_button->setIconSize(QSize(16, 16));
    m_button->setAutoRaise(true);
    m_button->setFocusPolicy(Qt::NoFocus);
    m_button->setPopupMode(QToolButton::InstantPopup);
    m_button->setFixedHeight(28);
    m_button->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    m_menu = new QMenu(m_button);
    m_button->setMenu(m_menu);

    // 点击按钮展开换肤列表（InstantPopup）；checkable 表示"菜单已展开"，
    // 由 QSS 的 :checked 上高亮；每次展开前重建菜单，新增皮肤无需重启即可看到
    m_button->setCheckable(true);
    connect(m_menu, &QMenu::aboutToShow, m_button, [this]() {
        m_button->setChecked(true);
        rebuildMenu();
    });
    connect(m_menu, &QMenu::aboutToHide, m_button, [this]() {
        m_button->setChecked(false);
    });

    // 放在右侧区：紧邻最小化按钮左侧
    QES::frameless::ToolWidgetDesc tool;
    tool.button = m_button;
    tool.owner  = ownerName();
    tool.id     = QStringLiteral("theme.switch");
    tool.order  = 100;
    provider->titleBar()->addToolWidget(tool);
    // 声明权限点 theme.switch 并绑定按钮显隐：父节点为插件名
    QES_PERMISSION_BIND(m_button, "theme.switch", "切换皮肤",
                        PermissionType::Button, "ThemePlugin",
                        "展开皮肤列表");

    // 皮肤列表/中文名由核心的 StyleCatalog 提供
    QES::StyleCatalog* catalog = QES::styleCatalog();
    if (catalog) {
        m_current = catalog->currentStyle();
    }


    const QString rootDir = QES::RuntimeConfig::runtimeRoot();
    const QString styleDir = QDir(rootDir).filePath(QStringLiteral("style"));

    // 每次启动都从资源补齐到运行目录，保证 Launcher 指定的 workspace 首屏有皮肤
    const int installed = installStyleResources(styleDir);
    if (installed > 0) {
        QES_LOGD("qss res installed: %d file(s) -> %s", installed,
                 styleDir.toUtf8().constData());
    }

    invoke_qssSetStyleDir(styleDir);


    rebuildMenu();

    // defaultStyle 非空时覆盖全局启动皮肤（由插件参数指定）
    const QString defaultStyle = param<QString>("defaultStyle","light");
    if (!defaultStyle.isEmpty()) {
        applyStyle(defaultStyle);
    }

    QES_LOGD("ThemePlugin: 换肤按钮已就位, 可用皮肤=%d, 当前=%s",
             catalog ? catalog->availableStyles().size() : 0,
             m_current.toUtf8().constData());
}

void ThemeListener::rebuildMenu()
{
    if (!m_menu) {
        return;
    }
    m_menu->clear();

    QES::StyleCatalog* catalog = QES::styleCatalog();
    const QStringList styles = catalog ? catalog->availableStyles() : QStringList();
    QStringList displayNames;
    for (int i = 0; i < styles.size(); ++i) {
        const QString id = styles.at(i);
        const QString text = catalog->styleDisplayName(id);
        displayNames.append(text);
        QAction* action = m_menu->addAction(text.isEmpty() ? id : text);
        action->setCheckable(true);
        action->setChecked(id == m_current);
        action->setData(id);
        const QString description = catalog->styleDescription(id);
        if (!description.isEmpty()) {
            action->setToolTip(description);
        }
        connect(action, &QAction::triggered, this, [this, action]() {
            applyStyle(action->data().toString());
        });
    }

    if (param<bool>("showNoneEntry", true)) {
        if (!styles.isEmpty()) {
            m_menu->addSeparator();
        }
        QAction* noneAction = m_menu->addAction(
            param<QString>("noneEntryText", QStringLiteral("恢复默认样式")));
        noneAction->setCheckable(true);
        noneAction->setChecked(m_current == QString::fromLatin1(kStyleNone));
        noneAction->setData(QString::fromLatin1(kStyleNone));
        connect(noneAction, &QAction::triggered, this, [this, noneAction]() {
            applyStyle(noneAction->data().toString());
        });
    }

    QES_LOGD("ThemePlugin: 皮肤菜单刷新, 数量=%d, 当前=%s, 菜单=%s",
             styles.size(), m_current.toUtf8().constData(),
             displayNames.join(QStringLiteral(" / ")).toUtf8().constData());
}

void ThemeListener::applyStyle(const QString& styleId)
{
    m_current = styleId;
    // 由 QssFileMonitor 落盘并应用，本插件只发事件
    setParam("defaultStyle",styleId);
    postEvent("qssSwitch", styleId);
}

void ThemeListener::onQssChanged(const QString& styleId)
{
    m_current = styleId.isEmpty() ? QString::fromLatin1(kStyleNone) : styleId;
    rebuildMenu();
}

void ThemeListener::onQssError(const QString& message)
{
    QES_LOGW("ThemePlugin: 换肤失败 %s", message.toUtf8().constData());
}
