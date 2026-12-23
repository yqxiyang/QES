#include "Plugin.h"

#include "RuntimeConfig.h"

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

void QES::Plugin::start(const QString &pluginName, const QJsonObject &metaJson)
{
    // 宿主在启动时一次性注入身份信息，插件内部无需 setter：
    // 名字参与依赖解析与资源归属（ownerName），元数据供插件读取自身配置
    m_plginName = pluginName;
    m_metaJson  = metaJson;

    // 启动参数经由 Qt 属性系统：先用当前 Q_PROPERTY 默认值幂等追加节点，
    // 再把配置里的值 setProperty 注入（覆盖默认值），最后才进 init()
    QES::RuntimeConfig* cfg = QES::RuntimeConfig::getInstance();
    cfg->ensurePluginArgs(pluginName, cfg->collectPluginArgs(this));
    cfg->applyPluginArgs(this, pluginName);

    init();
}

