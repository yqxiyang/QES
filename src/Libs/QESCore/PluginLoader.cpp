#include "PluginLoader.h"
#include <QDebug>
#include <Plugin.h>
#include "PluginException.h"
#include <QJsonArray>
#define CHECK_PLUGIN_IS_LOAD  if(!d->isLoad) QESPLG_THROW (pluginName(),QStringLiteral("该插件还未被加载"),PluginException::PluginNoLoad);
namespace QES{

struct  PluginLoaderPrivate
{
    QJsonObject m_plgMetaData;
    QString m_plgName;
    QString m_libPath ;
    IPlugin *m_defaultPlugin = nullptr;
    QPluginLoader m_pluginLoader;
    QMap<QString,IPlugin*> m_plgs;
    QES::fwdetail::ClassRegistry* registry;
    ShaderClassLoader m_classLoder;
    QStringList depends;
    bool isLoad=false;
};





}


using namespace QES;

QString PluginLoader::defExampleName = "defExampleName";




PluginLoader::PluginLoader(const QString &plgPath)
{
    d = new PluginLoaderPrivate;
    d->m_libPath = plgPath;
    QPluginLoader loader(plgPath);
    QJsonObject metaJson = loader.metaData();
    d->m_plgMetaData = metaJson["MetaData"].toObject();
    d->m_plgName     = metaJson["className"].toString();
    QJsonArray  array  = d->m_plgMetaData["depends"].toArray();
    //    QVariantList vList = array.toVariantList();

    for (int i = 0; i < array.size(); ++i) {
        d->depends.append(array.at(i).toString());
    }

    d->registry = new QES::fwdetail::ClassRegistry();
    d->m_pluginLoader.setFileName(plgPath);
}

PluginLoader::~PluginLoader()
{
    for (auto v : d->m_plgs) {
        v->closed();
        delete v;
    }
    if(d->m_defaultPlugin)
    {
        d->m_defaultPlugin->closed();
        delete d->m_defaultPlugin;
    }
    if(d->m_pluginLoader.isLoaded())
    {
        d->m_pluginLoader.unload();
        d->m_pluginLoader.deleteLater();
    }


    delete d->registry;
    delete d;
}

QJsonObject PluginLoader::metaData() const
{
    return d->m_plgMetaData;
}

QString PluginLoader::pluginName() const
{
    return d->m_plgName;
}

QString PluginLoader::pluginPath() const
{
    return d->m_libPath;
}

QStringList PluginLoader::pluginDepends()
{
    return d->depends;
}

ShaderClassLoader PluginLoader::classLoader()
{
    CHECK_PLUGIN_IS_LOAD
    return d->m_classLoder;
}



#include <QThread>
bool PluginLoader::load()
{

    if(d->isLoad) return true;




    // 当前线程绑定当前插件 ClassRegistry

    qDebug()<<Q_FUNC_INFO<<d->m_plgName<<d->registry;
    QES::fwdetail::RegistryScope scope(
        d->registry
        );
    d->registry->setName(d->m_plgName.toStdString());

    bool  isLoad = d->m_pluginLoader.load();
    if(isLoad)
    {
        d->m_defaultPlugin = dynamic_cast<IPlugin*>(d->m_pluginLoader.instance());
        if(!d->m_defaultPlugin)
        {
            QESPLG_THROW(pluginName(),QStringLiteral("该插件不是IPlugin的派生类"),PluginException::PluginAbiMismatch);
        }
        // DLL 已完成加载，正式构建 Registry

        d->registry->finalize();

        d->m_classLoder = ShaderClassLoader(new ClassLoader(d->m_defaultPlugin->classInfo()));


    }
    else
    {
        QESPLG_THROW(pluginName(),d->m_pluginLoader.errorString(),PluginException::PluginLoadFailed);
    }

    return d->isLoad = isLoad;
}

bool PluginLoader::unLoad()
{
    if(!d->m_pluginLoader.isLoaded()) return true;
    d->isLoad = false;
    return d->m_pluginLoader.unload();
}

IPlugin *PluginLoader::create(const QString &exampleName)
{
    CHECK_PLUGIN_IS_LOAD
    IPlugin*  p = nullptr;
    if(exampleName == PluginLoader::defExampleName)
    {
        p = d->m_defaultPlugin;
    }
    else
    {
        p =   d->m_plgs.value(exampleName,nullptr);
        if(p == nullptr)
        {
            p = dynamic_cast<IPlugin*>(d->m_pluginLoader.instance());
            d->m_plgs.insert(exampleName,p);
        }
    }
    if(!p)  QESPLG_THROW(pluginName(),QStringLiteral("该插件实例化失败"),PluginException::PluginAbiMismatch);
    return p;
}

IPlugin *PluginLoader::getPluginExample() const
{
    CHECK_PLUGIN_IS_LOAD

    if(!d->m_defaultPlugin)  QESPLG_THROW(pluginName(),QStringLiteral("该插件未被实例化"),PluginException::PluginInitFailed);
    return d->m_defaultPlugin;

}

QString PluginLoader::errorString() const
{
    return  d->m_pluginLoader.errorString();
}
