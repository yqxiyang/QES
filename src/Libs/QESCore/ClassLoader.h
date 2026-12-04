#ifndef CLASSLOADER_H
#define CLASSLOADER_H
#include <QDebug>
#include <QStringList>
#include "Plugin.h"

/**
 * @brief The ClassLoader class
 * 类加载器主要用于 获取插件中类信息的
 */
namespace QES {
class PluginLoader;

class ClassLoader
{
public:

    static QStringList findClassListByName(const QString &plgName);

    static QStringList findClassListByPugin(const QSharedPointer<PluginLoader> &plg);

    QStringList getClassList();

    template<typename T>
    T* create(const QString & clsName)
    {
        auto func =  m_classInfos.value(clsName,nullptr);
        T *p = (T*) func();
        return p;
    }

private:

    Q_DISABLE_COPY(ClassLoader)
    ClassLoader(const std::vector<QES::fwdetail::Entry> & info);
    QMap<QString, QES::fwdetail::CreateFunc> m_classInfos;
    friend  class PluginLoader;
    friend  struct PluginLoaderPrivate;
};
using ShaderClassLoader = QSharedPointer<ClassLoader>;
}
#endif // CLASSLOADER_H
