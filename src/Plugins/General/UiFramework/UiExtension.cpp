#include "UiExtension.h"

#include "AppWindow.h"
#include "AppWindowListener.h"

#include <QDebug>

namespace QES {
namespace ui {

UiExtension::UiExtension(QObject* parent)
    : QES::Plugin(parent)
    , m_listener(nullptr)
{
}

UiExtension::~UiExtension()
{
    // 正常路径 closed() 已销毁，此处仅兜底
    delete m_listener;
    m_listener = nullptr;
}

void UiExtension::init()
{
    // 时序由 depends:["UiFramework"] 保证：此处主窗口已创建，
    // addListener 会立即回调 onWindowReady()
    AppWindow* window = AppWindow::instance();

    m_listener = createListener();
    if (!m_listener) {
        qWarning() << "UiExtension::init createListener 返回空:" << plginName();
        return;
    }
    m_listener->setOwnerName(plginName());
    // 参数已由 Plugin::start() 注入到本插件对象的 Q_PROPERTY，
    // 把插件对象交给 Listener，装配时即可用 param<T>() 读取
    m_listener->setPlugin(this);
    window->addListener(m_listener);
}

bool UiExtension::closed()
{
    AppWindow* window = AppWindow::instance();
    if (m_listener) {
        window->removeListener(m_listener);
        delete m_listener;
        m_listener = nullptr;
    }
    window->removeByOwner(plginName());
    return QES::Plugin::closed();
}

} // namespace ui
} // namespace QES
