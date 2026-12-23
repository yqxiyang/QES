#include "NetworkSettingsPage.h"
#include "HighPerformanceNetworkPlugin.h"

#include "SettingsPage.h"

#include "HighPerformanceNetwork/NetworkManager.h"
#include "HighPerformanceNetwork/INetworkTransport.h"
#include "HighPerformanceNetwork/INetworkConfigWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <QESCore/Log.h>

namespace {
const char* const kPageId = "hpn.transports";

/// 协议类型 -> 中文显示名
QString typeDisplay(const QString& type)
{
    if (type == QLatin1String(HPN::UDP))       return QStringLiteral("UDP");
    if (type == QLatin1String(HPN::TCPServer)) return QStringLiteral("TCP 服务端");
    if (type == QLatin1String(HPN::TCPClient)) return QStringLiteral("TCP 客户端");
    return type;
}
} // namespace

// ============================================================================
// NetworkSettingsController
// ============================================================================

bool NetworkSettingsController::isNetType(const QString& type)
{
    return type == QLatin1String(HPN::UDP)
           || type == QLatin1String(HPN::TCPServer)
           || type == QLatin1String(HPN::TCPClient);
}

NetworkSettingsController::NetworkSettingsController(const QString& owner, QObject* parent)
    : QObject(parent)
    , m_owner(owner)
    , m_factory(qobject_cast<HighPerformanceNetworkPlugin*>(parent))
    , m_pageTitle(QStringLiteral("网络"))
{
    HighPerformanceNetworkPlugin* plugin = qobject_cast<HighPerformanceNetworkPlugin*>(parent);
    if (plugin) {
        m_pageTitle = plugin->settingsPageTitle();
    }

    HPN::NetworkManager* mgr = HPN::NetworkManager::instance();
    connect(mgr, &HPN::NetworkManager::transportCreated,
            this, &NetworkSettingsController::refresh);
    connect(mgr, &HPN::NetworkManager::transportDestroyed,
            this, &NetworkSettingsController::refresh);

    // 插件加载时可能已有传输（例如恢复上次会话），立即同步一次状态
    refresh();
}

NetworkSettingsController::~NetworkSettingsController()
{
    // 插件卸载：回收本插件注册的全部设置页
    QES::settings::SettingsRegistry::instance()->removeByOwner(m_owner);
}


void NetworkSettingsController::refresh()
{
    HPN::NetworkManager* mgr = HPN::NetworkManager::instance();
    const QStringList names = mgr->transportNames();

    int netCount = 0;
    for (const QString& name : names) {
        HPN::INetworkTransport* t = mgr->transport(name);
        if (t && isNetType(t->transportType())) {
            ++netCount;
        }
    }

    QES::settings::SettingsRegistry* reg = QES::settings::SettingsRegistry::instance();
    const QString id = QString::fromLatin1(kPageId);

    if (netCount > 0) {
        if (!reg->contains(id)) {
            QES::settings::SettingsPageDesc page;
            page.id      = id;
            page.title   = m_pageTitle;
            page.order   = 50;
            page.factory = &m_factory;
            if (reg->addPage(page, m_owner)) {
                QES_LOGD("HighPerformanceNetwork: 注册网络设置页, 当前网络项目=%d", netCount);
            }
        }
    } else {
        if (reg->contains(id)) {
            reg->removePage(id);
            QES_LOGD("HighPerformanceNetwork: 移除网络设置页（无网络项目）");
        }
    }
}

// ============================================================================
// NetworkSettingsPageFactory
// ============================================================================

NetworkSettingsPageFactory::NetworkSettingsPageFactory(HighPerformanceNetworkPlugin* plugin)
    : m_plugin(plugin)
{
}

QWidget* NetworkSettingsPageFactory::create(QWidget* parent)
{
    QWidget* page = new QWidget(parent);
    QHBoxLayout* root = new QHBoxLayout(page);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(8);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, page);
    root->addWidget(splitter, 1);

    // ---- 左侧：已创建的 UDP/TCP 传输列表 ----
    QListWidget* list = new QListWidget(splitter);

    HPN::NetworkManager* mgr = HPN::NetworkManager::instance();
    const QStringList names = mgr->transportNames();
    for (const QString& name : names) {
        HPN::INetworkTransport* t = mgr->transport(name);
        if (!t || !NetworkSettingsController::isNetType(t->transportType())) {
            continue;
        }
        const QString label = QStringLiteral("%1  [%2]")
                                  .arg(name, typeDisplay(t->transportType()));
        QListWidgetItem* item = new QListWidgetItem(label, list);
        item->setData(Qt::UserRole, name);
    }

    // ---- 右侧：所选传输的配置区（直接复用库的 INetworkConfigWidget）----
    QWidget* right = new QWidget(splitter);
    QVBoxLayout* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);

    QLabel* title = new QLabel(QStringLiteral("传输配置"), right);
    rightLayout->addWidget(title);

    QStackedWidget* stack = new QStackedWidget(right);
    rightLayout->addWidget(stack, 1);

    QLabel* hint = new QLabel(QStringLiteral("请在左侧选择一个网络项目"), right);
    hint->setAlignment(Qt::AlignCenter);
    stack->addWidget(hint);

    QPushButton* applyBtn = new QPushButton(QStringLiteral("应用配置"), right);
    applyBtn->setEnabled(false);
    rightLayout->addWidget(applyBtn);

    splitter->addWidget(list);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes(QList<int>() << 180 << 520);

    // 选择切换：为所选传输创建并加载对应的配置控件
    QObject::connect(list, &QListWidget::currentItemChanged, right,
                     [list, stack, applyBtn, mgr](QListWidgetItem* cur, QListWidgetItem*) {
                         applyBtn->setEnabled(cur != nullptr);
                         if (!cur) {
                             stack->setCurrentIndex(0);
                             return;
                         }
                         const QString name = cur->data(Qt::UserRole).toString();
                         HPN::INetworkTransport* t = mgr->transport(name);
                         if (!t) {
                             stack->setCurrentIndex(0);
                             return;
                         }
                         HPN::INetworkConfigWidget* cfg =
                             mgr->createConfigWidget(t->transportType(), stack);
                         if (!cfg) {
                             QLabel* noCfg = new QLabel(QStringLiteral("该类型无配置界面"), stack);
                             noCfg->setAlignment(Qt::AlignCenter);
                             stack->addWidget(noCfg);
                             stack->setCurrentWidget(noCfg);
                             return;
                         }
                         cfg->setConfig(t->config());
                         stack->addWidget(cfg);
                         stack->setCurrentWidget(cfg);
                     });

    // 应用：以新配置重启所选传输（先停后启），并把改动写回插件 params
    HighPerformanceNetworkPlugin* plugin = m_plugin;
    QObject::connect(applyBtn, &QPushButton::clicked, right,
                     [list, stack, mgr, page, plugin]() {
                         QListWidgetItem* cur = list->currentItem();
                         if (!cur) {
                             return;
                         }
                         const QString name = cur->data(Qt::UserRole).toString();
                         HPN::INetworkTransport* t = mgr->transport(name);
                         HPN::INetworkConfigWidget* cfg =
                             qobject_cast<HPN::INetworkConfigWidget*>(stack->currentWidget());
                         if (!t || !cfg) {
                             return;
                         }
                         const HPN::TransportConfig newCfg = cfg->getConfig();
                         mgr->stopTransport(name);
                         if (!mgr->startTransport(name, newCfg)) {
                             QMessageBox::warning(page, QStringLiteral("应用失败"),
                                                  QStringLiteral("传输 %1 以新配置启动失败").arg(name));
                             return;
                         }
                         // 配置界面改动以 name 为 key 写回 params：下次启动用新配置
                         if (plugin) {
                             HPN::TransportConfig stored = newCfg;
                             const HPN::TransportConfig old = plugin->paramFor(name);
                             if (!old.transportType.isEmpty()) {
                                 stored.transportType = old.transportType;
                             } else if (stored.transportType.isEmpty()) {
                                 stored.transportType = t->transportType();
                             }
                             if (!old.extra.isEmpty()) {
                                 stored.extra = old.extra;
                             }
                             plugin->upsertParam(name, stored);
                         }
                     });

    return page;
}

QString NetworkSettingsPageFactory::className() const
{
    return QStringLiteral("NetworkSettingsPage");
}
