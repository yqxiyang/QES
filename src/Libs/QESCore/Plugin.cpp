#include "Plugin.h"

QES::Plugin::Plugin(QObject *parent): QObject(parent), m_registry(fwdetail::currentRegistry())
{

}

QES::Plugin::~Plugin()
{
    // m_registry 是从 currentRegistry() 借用的指针，
    // 所有权归 PluginLoaderPrivate（由其析构释放），此处不得 delete，
    // 否则与 PluginLoader 构成双重释放。
}

QString QES::Plugin::plginName()
{
    return m_plginName;
}

QJsonObject QES::Plugin::metaJson()
{
    return m_metaJson;
}

const std::vector<QES::fwdetail::Entry> &QES::Plugin::classInfo() {
    return m_registry->entries();
}


bool QES::Plugin::isSupported() { return true; }

bool QES::Plugin::closed() { return true; }

void QES::Plugin::start()
{

    init();
}

void QES::Plugin::setMetaJson(const QJsonObject &json)
{
    m_metaJson = json;
}

void QES::Plugin::setPluginName(const QString &name)
{
    m_plginName = name;
}

