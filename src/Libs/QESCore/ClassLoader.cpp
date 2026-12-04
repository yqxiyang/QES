#include "ClassLoader.h"
#include "PluginManager.h"
using namespace QES;
ClassLoader::ClassLoader(const std::vector<fwdetail::Entry> &info)
{
    for (const auto clsInfo : info) {
        m_classInfos.insert(QString::fromStdString(clsInfo.name), clsInfo.create);
    }
}


QStringList ClassLoader::findClassListByName(const QString &plgName)
{
    SharedPlgLoader p = PluginManager::getInstance()->findPiuginLoaderByName(plgName);
    return findClassListByPugin(p);
}

QStringList ClassLoader::getClassList(){

    return  m_classInfos.keys();
}

QStringList ClassLoader::findClassListByPugin(const SharedPlgLoader &plg)
{
    QStringList plgNameList = plg->classLoader()->getClassList();

    return plgNameList;
}
