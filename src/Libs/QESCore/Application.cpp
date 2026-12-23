#include "Application.h"
#include <QDir>
#include <QFile>
#include <QPluginLoader>
#include <QFileInfo>
#include <QDebug>
#include <Plugin.h>
#include "PluginManager.h"
#include <QFile>
#include "EventBus.h"
#include "BusEvent.h"
#include "RuntimeConfig.h"
#include "Windows.h"
#include "QssFileMonitor.h"
#include "Log.h"
using namespace QES ;

//BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
//{
//    switch (fdwReason)
//    {
//    case DLL_PROCESS_ATTACH:
//        // 初始化
//        qDebug()<<Q_FUNC_INFO<<"初始化";
//        break;
//    case DLL_THREAD_ATTACH:
//        // 线程初始化
//        qDebug()<<Q_FUNC_INFO<<"线程初始化";
//        break;
//    case DLL_THREAD_DETACH:
//        // 线程清理
//        qDebug()<<Q_FUNC_INFO<<"线程清理";
//        break;
//    case DLL_PROCESS_DETACH:
//        // 清理
//        qDebug()<<Q_FUNC_INFO<<"清理";
//        break;
//    }
//    return TRUE;
//}


std::thread::id m_mainThreadId;
Application::Application(int argc, char **argv):QApplication(argc,argv)
    , m_busMager(nullptr)
    , m_plgMager(nullptr)
    , m_styleMonitor(nullptr)
{
    m_mainThreadId = std::this_thread::get_id();
    initApplication(argc,argv);
    // 构造函数不做任何业务加载，只投递**一次性**初始化任务
}

Application::~Application()
{
    if (m_styleMonitor) {
        m_styleMonitor->shutdownMonitor();
        delete m_styleMonitor;
        m_styleMonitor = nullptr;
    }
}

int Application::exec()
{
    // 先按配置套上启动皮肤，再创建插件，保证首屏就是目标外观
    if (m_styleMonitor) {
        m_styleMonitor->applyStyleFromConfig();
        QES_LOGD(m_styleMonitor->availableStyles().join(',').toStdString().c_str());
    }
    m_plgMager->createAllPlugins();
    return QApplication::exec();
}


void Application::initApplication(int argc, char **argv)
{
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    QFileInfo fileInfo(argv[0]);

    // 主线程总线使用 Qt 后端（QTimer 在 GUI 线程驱动），必须在任何
    // 订阅者创建之前标记并建好，否则界面订阅会跑到工作线程里执行
    m_busMager = EventBusManager::getInstance();
    EventBusManager::setManualDriveThread(m_mainThreadId);
    EventBusManager::getCurrentEventBus();

    const QString pluginPath = QString("%1%2plugins").arg(fileInfo.absoluteDir().path()).arg(QDir::separator());
    QDir pDir(pluginPath);
    qDebug()<<pDir<<pluginPath;

    // 运行时配置：bin/QESRuntime.json（与操作系统无关的配置都放在 bin 下）
    const QString configPath = RuntimeConfig::configFilePath();
    RuntimeConfig::getInstance()->load(configPath);

    // 服务线程池：配置优先，默认硬件并发数-1，统一钳制到 [2, 并发数]
    EventBusManager::initThreadPool(
        static_cast<std::size_t>(RuntimeConfig::getInstance()->threadPoolSize()));

    // QSS 换肤管理器：订阅 qssSwitch / qssReload 事件，皮肤选择记录在 QESRuntime.json
    m_styleMonitor = new QssFileMonitor(this);

    m_plgMager =  PluginManager::getInstance();
    m_plgMager->setPats(pDir);
    loadPlugins();

    // 插件清理必须在 QApplication 与顶层窗口存活时进行：
    // closed() 里会做 UI 还原（菜单栏/标题栏/托盘/订阅摘除），
    // 若拖到 CRT 静态析构阶段（QApplication 已销毁）操作 Widgets 必然崩溃。
    // 静态析构时 mg 会再进一次 destroy()，此时 m_loaders 已空，无副作用。
    connect(this, &QApplication::aboutToQuit, this, []() {
        PluginManager::getInstance()->destroy();
    });

    // 插件都加载完之后（各 DLL 的静态登记已完成）打印事件清单，
    // 并对"同名事件发布签名 != 订阅签名"的情况告警
    BusEventRegistry::instance()->logSummary();

}

void Application::loadPlugins()
{

    m_plgMager->loadPlugins();

}
