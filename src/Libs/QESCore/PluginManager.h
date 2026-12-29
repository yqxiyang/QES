#ifndef PLUGINMANAGER_H
#define PLUGINMANAGER_H
#include "QESCore_global.h"
#include <QDir>
#include <QPluginLoader>
#include <QMap>
#include <QSet>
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

    /// 当前平台的插件文件通配符（Windows: *.dll，Linux: *.so，macOS: *.dylib）
    static QStringList pluginFileFilters();
    /// 按当前平台约定把插件基名映射为共享库文件名
    static QString pluginFileName(const QString& baseName);

    QDir pats() const;
    void setPats(const QDir &pats);
    SharedPlgLoader loadPlugin(const QString &path);
    void  destroy();
    ~PluginManager();

    /**返回所有已加载插件的名称*/
    QStringList  pluginList() const;
    QList<SharedPlgLoader>  pluginLoaderList() const;
    SharedPlgLoader findPiuginLoaderByName(const QString & name);



    void createAllPlugins();



private:
    void loadPlugins();
    /// 预扫描插件目录（只读元数据不加载 DLL），建立 json name -> 文件路径映射，
    /// 使 depends 按 name 定位依赖，与磁盘文件名解耦
    void scanPluginMetaData();
    PluginManager();

    void publisherPluginLoadeAll();



    static PluginManager mg;
    QDir m_pats;
    QMap<QString,  SharedPlgLoader >m_loaders;
    QMap<QString, QString> m_nameToPath;
    QSet<QString> m_loading;    ///< 正在加载中的插件名（循环依赖检测）
    QStringList m_loadOrder;    ///< 加载顺序（destroy 按逆序清理，被依赖的基础设施最后销毁）
    QMap<QString, QObject*> m_pluginObjects; ///< 已实例化插件对象，供退出时回写启动参数
    friend  class  Application;
};

}


#endif // PLUGINMANAGER_H
