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
#ifdef Q_OS_WIN
#include <Windows.h>
#endif
#include "QssFileMonitor.h"
#include "Log.h"
#include "Orm.h"
#include "SqlConfig.h"
#include <QJsonObject>
#include <PermissionManager.h>
#include <QTimer>
using namespace QES ;

namespace {

// 全局数据库：整个程序只有这一份配置（QESRuntime.json 顶层 database 节点），
// 启动时由 Storage::Orm 一次性 configure。之后所有库/插件只通过
// Storage::Orm::sqlConnection()/getConnection() 取全局连接，不再各自配置或建独立 manager。
void configureGlobalDatabase()
{
    Storage::DBConfig cfg;
    const QJsonObject node = RuntimeConfig::getInstance()->databaseConfig();
    if (!node.isEmpty()) {
        cfg.driver   = node.value(QStringLiteral("driver")).toString(cfg.driver);
        cfg.host     = node.value(QStringLiteral("host")).toString(cfg.host);
        cfg.port     = node.value(QStringLiteral("port")).toInt(cfg.port);
        cfg.database = node.value(QStringLiteral("database")).toString(cfg.database);
        cfg.username = node.value(QStringLiteral("username")).toString(cfg.username);
        cfg.password = node.value(QStringLiteral("password")).toString(cfg.password);
        cfg.options  = node.value(QStringLiteral("options")).toString(cfg.options);
    }
    if (cfg.driver.trimmed().isEmpty())
        cfg.driver = QString::fromLatin1(Storage::QES_SQL_DEFAULT_DRIVER);

    // SQLite：未配置 database 时默认 <bin>/qes.db，相对路径按 <bin> 解析
    // （不依赖进程工作目录）；":memory:" 原样保留
    if (cfg.driver == QLatin1String(Storage::SqlDriver::SQLite)) {
        if (cfg.database.trimmed().isEmpty())
            cfg.database = QStringLiteral("qes.db");
        if (cfg.database != QLatin1String(":memory:") && QDir::isRelativePath(cfg.database))
            cfg.database = QDir(RuntimeConfig::runtimeRoot()).filePath(cfg.database);
        cfg.database = QDir::cleanPath(cfg.database);
    }

    if (!Storage::Orm::configure(cfg)) {
        qCritical() << "全局数据库配置失败:" << cfg.driver << cfg.database;
        return;
    }
    QES_LOGD("全局数据库已配置: %s | %s",
             cfg.driver.toUtf8().constData(),
             cfg.database.toUtf8().constData());
}

} // namespace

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
Application::Application(int &argc, char **argv):QApplication(argc,argv)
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
    QTimer::singleShot(0,this,[this]{
        m_plgMager->createAllPlugins();
    });

    return QApplication::exec();
}


void Application::initApplication(int &argc, char **argv)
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

    // 统一运行期工作目录为 <bin>（例如 bin/win/debug → bin）：
    // QSS 里的 url(./style/<皮肤id>/image/...) 相对进程工作目录解析，
    // 切到 <bin> 后，无论从 Qt Creator / 终端 / Launcher 启动都能命中同一套资源。
    // 插件目录（argv[0] 绝对目录）与 QESRuntime.json（runtimeRoot）均为绝对路径，
    // 不受 cwd 切换影响；可执行文件与库仍留在 bin/<os>/<mode>。
    const QString runtimeRoot = RuntimeConfig::runtimeRoot();
    if (!runtimeRoot.isEmpty() && QDir::setCurrent(runtimeRoot)) {
        QES_LOGD("运行工作目录: %s", qPrintable(QDir::currentPath()));
    } else {
        QES_LOGW("无法切换运行工作目录到: %s", qPrintable(runtimeRoot));
    }

    // 运行时配置：bin/QESRuntime.json（与操作系统无关的配置都放在 bin 下）
    const QString configPath = RuntimeConfig::configFilePath();
    RuntimeConfig::getInstance()->load(configPath);

    // 全局数据库：按配置一次性配置 Storage，之后各库/插件只取连接
    configureGlobalDatabase();

    // 权限系统是框架级安全能力，不随插件 enable 配置启停：启动阶段固定初始化。
    // 仅当 QESRuntime.json 顶层 permissionBypassToken 与数据库首次初始化写入的
    // 加密解锁串一致时才跳过权限加载；否则强制激活登录与权限校验（fail-closed）。
    {
        const QJsonObject permArgs = RuntimeConfig::getInstance()->pluginArgs(
                    QStringLiteral("PermissionPlugin"));
        const bool seed = permArgs.value(QStringLiteral("seedOnStart")).toBool(true);
        PermissionManager* pm = PermissionManager::instance();
        if (!pm->start(seed, RuntimeConfig::getInstance()->permissionBypassToken())) {
            qCritical() << "权限核心初始化失败（按 fail-closed 策略拒绝放行）:"
                        << pm->lastError();
        } else {
            QES_LOGD("权限核心已就绪: active=%s bypassed=%s",
                     pm->isActive() ? "true" : "false",
                     pm->isBypassed() ? "true" : "false");
        }
    }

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
        // 界面插件全部卸载后再停权限核心（停后台执行器、清空内存快照）
        PermissionManager::instance()->stop();
    });

    // 插件都加载完之后（各 DLL 的静态登记已完成）打印事件清单，
    // 并对"同名事件发布签名 != 订阅签名"的情况告警
    BusEventRegistry::instance()->logSummary();

}

void Application::loadPlugins()
{

    m_plgMager->loadPlugins();

}
