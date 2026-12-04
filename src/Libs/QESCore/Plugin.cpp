#include "Plugin.h"

QES::PluginBase::PluginBase(QObject *parent): QObject(parent), m_registry(fwdetail::currentRegistry())
{

}

QES::PluginBase::~PluginBase()
{
    delete m_registry;
}

const std::vector<QES::fwdetail::Entry> &QES::PluginBase::classInfo() {
    return m_registry->entries();
}


bool QES::PluginBase::isSupported() { return true; }

bool QES::PluginBase::closed() { return true; }

void QES::PluginBase::start()
{

    init();
}

