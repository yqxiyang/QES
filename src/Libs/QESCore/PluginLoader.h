#ifndef PLGINLOADER_H
#define PLGINLOADER_H
#include <Plugin.h>
#include <QPluginLoader>
#include "SharedPointer.h"
#include <QMap>
#include "ClassLoader.h"
namespace QES {
struct  PluginLoaderPrivate;
class PluginLoader
{
public:
    PluginLoader(const QString &plgPath);
    ~PluginLoader();
    /**
     * @brief metaData 返回 插件中的json 字符串信息
     * @return
     */
    QJsonObject metaData() const;
    /**
     * @brief pluginName 返回插件名称
     * @return
     */
    QString pluginName() const;

    QString pluginPath() const;

    QStringList pluginDepends();

    ShaderClassLoader classLoader();


    bool load();
    bool unLoad();
    IPlugin * create(const QString &exampleName = defExampleName);/***理论说插件只能有一个实例** 这个函数暂时能够被使用**/
    IPlugin *getPluginExample() const;


    QString errorString() const;

private:
    PluginLoaderPrivate* d;
    static QString defExampleName ;

};

using SharedPlgLoader = QSharedPointer<PluginLoader>;
}


#endif // PLGINLOADER_H
