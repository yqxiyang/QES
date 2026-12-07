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
using namespace QES ;
std::thread::id m_mainThreadId;
Application::Application(int argc, char **argv):QApplication(argc,argv)
{
    m_mainThreadId = std::this_thread::get_id();
    initApplication(argc,argv);
    // 构造函数不做任何业务加载，只投递**一次性**初始化任务
}

Application::~Application()
{

}

int Application::exec()
{
    return QApplication::exec();
}


void Application::initApplication(int argc, char **argv)
{
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    QFileInfo fileInfo(argv[0]);

    // 主线程总线使用 Qt 后端（QTimer 在 GUI 线程驱动），必须在任何
    // 订阅者创建之前标记并建好，否则界面订阅会跑到工作线程里执行
    EventBusManager::setManualDriveThread(m_mainThreadId);
    EventBusManager::getCurrentEventBus();

    const QString pluginPath = QString("%1%2plugins").arg(fileInfo.absoluteDir().path()).arg(QDir::separator());
    QDir pDir(pluginPath);
    qDebug()<<pDir<<pluginPath;
    m_plgMager =  PluginManager::getInstance();
    m_plgMager->setPats(pDir);
    loadPlugins();

    // 插件都加载完之后（各 DLL 的静态登记已完成）打印事件清单，
    // 并对"同名事件发布签名 != 订阅签名"的情况告警
    BusEventRegistry::instance()->logSummary();
}

void Application::loadPlugins()
{

    m_plgMager->loadPlugins();

}
