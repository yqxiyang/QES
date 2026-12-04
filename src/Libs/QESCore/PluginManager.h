#ifndef PLUGINMANAGER_H
#define PLUGINMANAGER_H
#include "QESCore_global.h"
#include <QDir>
#include <QPluginLoader>
#include <QMap>
#include "Plugin.h"
#include <QDebug>
#include <QList>
#include "PluginLoader.h"
namespace  QES {
class PluginLoader;
class QESCORE_EXPORT PluginManager
{

public:
    static PluginManager *getInstance();

    QDir pats() const;
    void setPats(const QDir &pats);
    SharedPlgLoader loadPlugin(const QString &path);
    void  destroy();
    ~PluginManager();

    /**返回所有已加载插件的名称*/
    QStringList  pluginList() const;
    QList<SharedPlgLoader>  pluginLoaderList() const;
    SharedPlgLoader findPiuginLoaderByName(const QString & name);





private:
    void loadPlugins();
    PluginManager();





    static PluginManager mg;
    QDir m_pats;
    QMap<QString,  SharedPlgLoader >m_loaders;
    friend  class  Application;
};

}


#endif // PLUGINMANAGER_H
