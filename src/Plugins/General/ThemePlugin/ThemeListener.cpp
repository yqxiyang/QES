#include "ThemeListener.h"

#include "AppWindow.h"
#include "TitleBarProvider.h"
#include "TitleBar.h"

#include <QDebug>
#include <QMenu>
#include <QStyle>
#include <QToolButton>

#include <QESCore/StyleCatalog.h>
#include <QESCore/RuntimeConfig.h>
#include <QESCore/Log.h>

namespace {
const char* const kStyleNone = "none";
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
    m_button->setToolTip(param<QString>("buttonToolTip", QStringLiteral("切换皮肤")));
    m_button->setIcon(m_button->style()->standardIcon(QStyle::SP_TitleBarMenuButton));
    m_button->setIconSize(QSize(16, 16));
    m_button->setAutoRaise(true);
    m_button->setFocusPolicy(Qt::NoFocus);
    m_button->setPopupMode(QToolButton::InstantPopup);
    m_button->setFixedSize(28, 28);

    m_menu = new QMenu(m_button);
    m_button->setMenu(m_menu);

    // 点击反馈：InstantPopup 一按下就弹菜单，pressed 一闪而过几乎看不见，
    // 这里用 checkable 表示"菜单已展开"，由 QSS 的 :checked 上高亮；
    // 顺带在每次展开前重建菜单，新增皮肤无需重启即可看到
    m_button->setCheckable(true);
    connect(m_menu, &QMenu::aboutToShow, m_button, [this]() {
        m_button->setChecked(true);
        rebuildMenu();
    });
    connect(m_menu, &QMenu::aboutToHide, m_button, [this]() {
        m_button->setChecked(false);
    });

    // 放在右侧区：紧邻最小化按钮左侧
    provider->titleBar()->addRightWidget(m_button, ownerName());

    // 皮肤列表/中文名由核心的 StyleCatalog 提供
    QES::StyleCatalog* catalog = QES::styleCatalog();
    if (catalog) {
        m_current = catalog->currentStyle();
    }

    // defaultStyle 非空时覆盖全局启动皮肤（由插件参数指定）
    const QString defaultStyle = param<QString>("defaultStyle");
    if (!defaultStyle.isEmpty()) {
        applyStyle(defaultStyle);
    }

    rebuildMenu();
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
