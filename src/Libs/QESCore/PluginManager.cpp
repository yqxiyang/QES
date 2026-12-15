#include "PluginManager.h"
#include "PluginLoader.h"
#include "PluginException.h"
#include "RuntimeConfig.h"

#include <EventBus.h>

using namespace  QES;





PluginManager PluginManager:: mg;
PluginManager::PluginManager():m_pats("./plugins"){
    //    qDebug()<<Q_FUNC_INFO;
}

void PluginManager::publisherPluginLoadeAll()
{




    EventBusManager::getInstance()->dispatchEvent(makeEvent("PluginsLoaded"));



}

PluginManager::~PluginManager()
{
    destroy();
}

QStringList PluginManager::pluginList() const
{
    return  m_loaders.keys();
}

QList<SharedPlgLoader> PluginManager::pluginLoaderList() const
{
    return m_loaders.values();
}

SharedPlgLoader PluginManager::findPiuginLoaderByName(const QString &name)
{
    auto p = m_loaders.value(name,SharedPlgLoader(nullptr));
    if(!p)
    {
        QESPLG_THROW(name,"未找到该插件加载器",PluginException::PluginNoLoad);
    }
    return p;
}

void PluginManager::createAllPlugins()
{


    for (auto plgName : m_loadOrder) {


        SharedPlgLoader loader = m_loaders.value(plgName);
        IPlugin* plugin =  loader->create();
        if(plugin->isSupported())
        {
            plugin->setPluginName(plgName);
            plugin->setMetaJson(loader->metaData());
            qDebug() << "load success:" <<loader->pluginPath()<<plugin<<loader->pluginName()<<loader->metaData();
            plugin->start();

        }
        else
        {
            loader->unLoad();
            throw  PluginException(plgName,"插件不能被加载",PluginException::PluginNotSupported);
        }
    }


    // 全部 start() 完成后通知"扩展已就绪"：按加载逆序，
    // 依赖方先收到，被依赖的基础框架最后确认所有扩展就位。
    for (int i = m_loadOrder.size() - 1; i >= 0; --i) {
        SharedPlgLoader loader = m_loaders.value(m_loadOrder.at(i));
        if (!loader) {
            continue;
        }
        try {
            loader->getPluginExample()->extensionsInitialized();
        } catch (const PluginException& e) {
            qWarning() << "extensionsInitialized 通知失败:" << e.message();
        }
    }

    publisherPluginLoadeAll();

}

void PluginManager::loadPlugins()
{
    scanPluginMetaData();

    QStringList plugins = m_pats.entryList({"*.dll"}, QDir::Files);

    for (const QString &plg : plugins)
    {
        QString fullPath = m_pats.absoluteFilePath(plg);
        try
        {
            // 运行时配置过滤：先只读元数据，被禁用的插件不加载 DLL
            PluginLoader probe(fullPath);
            const QJsonObject meta = probe.metaData();
            QString name = meta.value(QStringLiteral("name")).toString();
            if (name.isEmpty()) {
                name = probe.pluginName();
            }
            if (name.isEmpty()) {
                name = QFileInfo(fullPath).baseName();
            }
            if (!RuntimeConfig::getInstance()->isPluginEnabled(name, meta)) {
                qDebug() << "运行时配置禁用插件:" << name;
                continue;
            }

            (void)loadPlugin(fullPath);
        }
        catch(PluginException e)
        {
            qDebug()<<"code:" <<e.code()<<"message:" << e.message();
        }
    }




}

void PluginManager::scanPluginMetaData()
{
    m_nameToPath.clear();
    const QStringList plugins = m_pats.entryList({"*.dll"}, QDir::Files);
    for (const QString &plg : plugins)
    {
        const QString fullPath = m_pats.absoluteFilePath(plg);
        // metaData() 只读取 JSON 元数据，不会加载 DLL
        PluginLoader probe(fullPath);
        QString name = probe.metaData().value(QStringLiteral("name")).toString();
        if (name.isEmpty()) {
            name = QFileInfo(fullPath).baseName();
        }
        m_nameToPath.insert(name, fullPath);
    }
}

QDir PluginManager::pats() const
{
    return m_pats;
}

void PluginManager::setPats(const QDir &pats)
{
    m_pats = pats;
    m_nameToPath.clear();   // 目录变更后映射失效，下次加载依赖前重建
}

SharedPlgLoader PluginManager::loadPlugin(const QString &path)
{

    SharedPlgLoader  loader (new PluginLoader(path));

    // 规范名统一取 json 的 name 字段（depends 声明也用它），
    // 空则退回类名、再退回文件 baseName。
    // 不能用 className 作 key：depends 里写的是 name，
    // 两者不一致会导致 contains(dep) 永远失败、插件被重复加载。
    QString plgName = loader->metaData().value(QStringLiteral("name")).toString();
    if (plgName.isEmpty()) plgName = loader->pluginName();
    if (plgName.isEmpty()) plgName = QFileInfo(path).baseName();

    // 运行时配置禁用：主扫描已提前跳过，这里拦住"被依赖递归加载"的路径，
    // 让依赖方因异常一并放弃加载，避免禁用插件被间接拉起。
    if (!RuntimeConfig::getInstance()->isPluginEnabled(plgName, loader->metaData())) {
        QESPLG_THROW(plgName, QStringLiteral("插件已被运行时配置禁用，依赖方一并跳过"),
                     PluginException::PluginNotSupported);
    }

    // 加载前去重：同一插件（依赖递归 + 主扫描 + 多个依赖方）只加载一次。
    // 重复加载会让后一个 loader 覆盖 m_loaders 中的前一个，
    // 前一个 registry 被释放后，已实例化插件的 classInfo() 即访问悬垂指针。
    if (m_loaders.contains(plgName)) {
        return m_loaders.value(plgName);
    }

    // 循环依赖检测：A depends B、B depends A 会无限递归直至栈溢出，
    // 加载中集合命中即拒绝；集合在成功或异常路径都会移除
    if (m_loading.contains(plgName)) {
        QESPLG_THROW(plgName, QStringLiteral("检测到循环依赖"), PluginException::PluginLoadFailed);
    }
    m_loading.insert(plgName);

    try {
        //先加载依赖项插件（按 json name 查预扫描映射定位真实文件，
        //与磁盘文件名解耦；查不到时退回按名字拼路径的旧行为）
        if (m_nameToPath.isEmpty()) {
            scanPluginMetaData();
        }
        QStringList depends = loader->pluginDepends();

        foreach (const QString & dep, depends) {
            if(!m_loaders.contains(dep))
            {
                QString depPath = m_nameToPath.value(dep);
                if (depPath.isEmpty()) {
                    depPath = m_pats.absoluteFilePath(dep);
                }
                loadPlugin(depPath);
            }
        }

        loader->load();
        m_loaders.insert(plgName,loader);
        m_loadOrder.append(plgName);

    } catch (...) {
        m_loading.remove(plgName);
        throw;
    }
    m_loading.remove(plgName);

    return  loader;
}

void PluginManager::destroy()
{
    // 卸载前通知：逆序，依赖方先收到；此时其他插件仍存活，
    // 可以安全归还扩展点/摘除回调（closed() 时它们可能已销毁）。
    for (int i = m_loadOrder.size() - 1; i >= 0; --i) {
        SharedPlgLoader loader = m_loaders.value(m_loadOrder.at(i));
        if (!loader) {
            continue;
        }
        try {
            loader->getPluginExample()->aboutToUnload();
        } catch (const PluginException& e) {
            qWarning() << "aboutToUnload 通知失败:" << e.message();
        }
    }

    // 按加载逆序清理：依赖方先 closed，被依赖的基础设施最后销毁。
    // 例如 UiFramework 作为依赖最先加载，其 AppWindow 最后析构，
    // 其他插件 closed() 里的 removeByOwner/UI 还原才有存活的操作对象。
    for (int i = m_loadOrder.size() - 1; i >= 0; --i) {
        SharedPlgLoader loader = m_loaders.take(m_loadOrder.at(i));
        // loader 离开作用域且无人持有时析构，触发插件 closed() 与 DLL 卸载
    }
    m_loadOrder.clear();
    m_loaders.clear();
}

PluginManager *PluginManager::getInstance(){

    return &mg;
}
