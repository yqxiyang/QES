#include "FramelessPlugin.h"

#include "FramelessManager.h"
#include "AppWindow.h"

#include <QDebug>

FramelessUiListener::FramelessUiListener(QObject* plugin)
    : m_plugin(plugin)
{
}

QString FramelessUiListener::ownerName() const
{
    return m_plugin ? QString::fromLatin1(m_plugin->metaObject()->className())
                    : QStringLiteral("Frameless");
}

void FramelessUiListener::onWindowReady(QES::ui::AppWindow& shell)
{
    // 注册外部 manager：AppWindow 接管所有权，卸载时 removeByOwner 连带回收
    if (shell.addManager(new QES::frameless::FramelessManager(&shell), ownerName())) {
        qDebug() << "FramelessManager 已注册，无边框窗口生效";
    }
}

void FramelessUiListener::onWindowClosing(QES::ui::AppWindow& shell)
{
    shell.removeByOwner(ownerName());
}

FramelessPlugin::FramelessPlugin(QObject* parent)
    : QES::Plugin(parent)
    , m_listener(new FramelessUiListener(this))
{
    qDebug() << Q_FUNC_INFO;
}

FramelessPlugin::~FramelessPlugin()
{
    delete m_listener;
    m_listener = nullptr;
}

void FramelessPlugin::init()
{
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();
    if (shell) {
        shell->addListener(m_listener);
    }
}

bool FramelessPlugin::closed()
{
    QES::ui::AppWindow* shell = QES::ui::AppWindow::instance();
    if (shell) {
        shell->removeListener(m_listener);
        shell->removeByOwner(QString::fromLatin1(metaObject()->className()));
    }
    return QES::Plugin::closed();
}
