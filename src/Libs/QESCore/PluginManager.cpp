#include "PluginManager.h"
#include "PluginLoader.h"
#include "PluginException.h"



using namespace  QES;





PluginManager PluginManager:: mg;
PluginManager::PluginManager():m_pats("./plugins"){
    //    qDebug()<<Q_FUNC_INFO;
}

PluginManager::~PluginManager()
{
    //    qDebug()<<Q_FUNC_INFO;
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

void PluginManager::loadPlugins()
{
    QStringList plugins = m_pats.entryList({"*.dll"}, QDir::Files);

    for (const QString &plg : plugins)
    {
        QString fullPath = m_pats.absoluteFilePath(plg);
        try
        {

            (void)loadPlugin(fullPath);
        }
        catch(PluginException e)
        {
            qDebug()<<"code:" <<e.code()<<"message:" << e.message();
        }
    }

}

QDir PluginManager::pats() const
{
    return m_pats;
}

void PluginManager::setPats(const QDir &pats)
{
    m_pats = pats;
}

SharedPlgLoader PluginManager::loadPlugin(const QString &path)
{

    SharedPlgLoader  loader (new PluginLoader(path));
    QString plgName = loader->pluginName();
    plgName = plgName.isEmpty() ? QFileInfo(path).baseName() : plgName;

    //先加载依赖项插件
    QStringList depends = loader->pluginDepends();

    foreach (const QString & dep, depends) {
        if(!m_loaders.contains(dep))
        {

            loadPlugin(m_pats.absoluteFilePath(dep));
        }
    }

    loader->load();


    IPlugin* plugin =  loader->create();
    if(plugin->isSupported())
    {
        plugin->setPluginName(plgName);
        plugin->setMetaJson(loader->metaData());
        qDebug() << "load success:" << path<<plugin<<loader->pluginName()<<loader->metaData();
        plugin->start();
        m_loaders.insert(plgName,loader);
    }
    else
    {
        loader->unLoad();
        throw  PluginException(plgName,"插件不能被加载",PluginException::PluginNotSupported);
    }






    return  loader;
}

void PluginManager::destroy()
{
    m_loaders.clear();
}

PluginManager *PluginManager::getInstance(){

    return &mg;
}
