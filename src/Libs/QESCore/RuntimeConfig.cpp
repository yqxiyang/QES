#include "RuntimeConfig.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMetaObject>
#include <QMetaProperty>
#include "ParamFormat.h"
#include <QVariant>

namespace QES {

namespace {
bool isPlatformDir(const QString& name)
{
    return name == QStringLiteral("win") || name == QStringLiteral("windows")
        || name == QStringLiteral("linux") || name == QStringLiteral("mac");
}

bool isConfigDir(const QString& name)
{
    return name == QStringLiteral("debug") || name == QStringLiteral("release");
}
}

QString RuntimeConfig::runtimeRoot()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    QDir dir(appDir);

    // bin/win/debug → bin
    if (isConfigDir(QFileInfo(appDir).fileName().toLower())) {
        QDir parent = dir;
        if (!parent.cdUp()) {
            return appDir;
        }
        if (isPlatformDir(QFileInfo(parent.absolutePath()).fileName().toLower())) {
            QDir root = parent;
            if (root.cdUp()) {
                return root.absolutePath();
            }
        }
        return parent.absolutePath();
    }

    // bin/win → bin
    if (isPlatformDir(QFileInfo(appDir).fileName().toLower())) {
        if (dir.cdUp()) {
            return dir.absolutePath();
        }
    }
    return appDir;
}

QString RuntimeConfig::configFilePath()
{
    return QDir(runtimeRoot()).filePath(QStringLiteral("QESRuntime.json"));
}

RuntimeConfig* RuntimeConfig::getInstance()
{
    // 进程生命周期单例：插件查询可能发生在静态析构阶段，不能随退出销毁
    static RuntimeConfig* s_instance = new RuntimeConfig();
    return s_instance;
}

RuntimeConfig::RuntimeConfig()
    : m_uiEnabled(true)
//    , m_styleFile(QStringLiteral("black"))
    , m_threadPoolSize(0)
{
}

bool RuntimeConfig::load(const QString& filePath)
{
    // 每次加载先恢复默认值：配置缺失/无效时等价于"全部启用"
    m_uiEnabled = true;
//    m_styleFile = QStringLiteral("black");
    m_threadPoolSize = 0;
    m_database = QJsonObject();
    m_permissionBypassToken.clear();
    m_plugins = QJsonObject();
    m_disabledPlugins.clear();

    QFile file(filePath);
    if (!file.exists()) {
        qDebug() << "未找到运行时配置，全部插件启用:" << filePath;
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "运行时配置无法读取，全部插件启用:" << filePath;
        return false;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        qWarning() << "运行时配置解析失败，全部插件启用:"
                   << filePath << error.errorString();
        return false;
    }

    const QJsonObject root = document.object();
    m_uiEnabled = root.value(QStringLiteral("ui")).toBool(true);
//    m_styleFile = root.value(QStringLiteral("style"))
//                      .toString(QStringLiteral("black")).trimmed();
    m_threadPoolSize = root.value(QStringLiteral("threadPoolSize")).toInt(0);
    m_database = root.value(QStringLiteral("database")).toObject();
    m_permissionBypassToken = root.value(QStringLiteral("permissionBypassToken"))
                                      .toString().trimmed();

    const QJsonObject plugins = root.value(QStringLiteral("plugins")).toObject();
    m_plugins = plugins;
    for (QJsonObject::const_iterator it = plugins.constBegin();
         it != plugins.constEnd(); ++it) {
        // 新格式：值为对象，读 enable；旧格式：值为 bool，false 表示禁用
        const QJsonValue v = it.value();
        bool enabled = true;
        if (v.isObject()) {
            enabled = v.toObject().value(QStringLiteral("enable")).toBool(true);
        } else if (v.isBool()) {
            enabled = v.toBool();
        }
        if (!enabled) {
            m_disabledPlugins.insert(it.key());
        }
    }

    qDebug() << "运行时配置已加载:" << filePath
             << "ui=" << m_uiEnabled
             << "禁用插件=" << m_disabledPlugins;
    return true;
}

bool RuntimeConfig::uiEnabled() const
{
    return m_uiEnabled;
}

QString RuntimeConfig::styleFile() const
{
    return m_styleFile;
}

int RuntimeConfig::threadPoolSize() const
{
    return m_threadPoolSize < 0 ? 0 : m_threadPoolSize;
}

QJsonObject RuntimeConfig::databaseConfig() const
{
    return m_database;
}

QString RuntimeConfig::permissionBypassToken() const
{
    return m_permissionBypassToken;
}

bool RuntimeConfig::setPermissionBypassToken(const QString& token)
{
    const QString trimmed = token.trimmed();
    QJsonObject root = readConfigRoot();
    if (root.isEmpty() && !QFile::exists(configFilePath())) {
        // 配置文件不存在：用内存中的当前配置重建根对象，避免写回后丢失其它节点
        root.insert(QStringLiteral("ui"), m_uiEnabled);
        if (!m_database.isEmpty())
            root.insert(QStringLiteral("database"), m_database);
        root.insert(QStringLiteral("plugins"), m_plugins);
    }
    if (trimmed.isEmpty())
        root.remove(QStringLiteral("permissionBypassToken"));
    else
        root.insert(QStringLiteral("permissionBypassToken"), trimmed);
    if (!writeConfigRoot(root))
        return false;
    m_permissionBypassToken = trimmed;
    return true;
}

QJsonObject RuntimeConfig::pluginArgs(const QString& pluginName) const
{
    return m_plugins.value(pluginName).toObject();
}

QJsonObject RuntimeConfig::readConfigRoot() const
{
    QFile file(configFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return QJsonObject();
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    return document.isObject() ? document.object() : QJsonObject();
}

bool RuntimeConfig::writeConfigRoot(const QJsonObject& root)
{
    QFile file(configFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "运行时配置无法写回:" << configFilePath();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

bool RuntimeConfig::writePluginNode(const QString& name, const QJsonObject& node)
{
    // 每次写回都重读文件再合并，保留 ui/style/threadPoolSize 与其它插件节点
    QJsonObject root = readConfigRoot();
    QJsonObject plugins = root.value(QStringLiteral("plugins")).toObject();
    plugins.insert(name, node);
    root.insert(QStringLiteral("plugins"), plugins);
    return writeConfigRoot(root);
}

bool RuntimeConfig::ensurePluginArgs(const QString& pluginName, const QJsonObject& defaults)
{
    if (pluginName.isEmpty() || m_plugins.contains(pluginName)) {
        return false;                            // 已存在：调用方直接读取，不追加
    }
    QJsonObject node;
    node.insert(QStringLiteral("enable"), true);
    for (QJsonObject::const_iterator it = defaults.constBegin();
         it != defaults.constEnd(); ++it) {
        if (it.key() != QStringLiteral("enable")) {
            node.insert(it.key(), it.value());
        }
    }
    m_plugins.insert(pluginName, node);           // 内存先更新，写盘失败也保持进程内一致
    writePluginNode(pluginName, node);            // 缺失即把默认值写入配置文件
    return true;
}

QJsonObject RuntimeConfig::collectPluginArgs(const QObject* plugin) const
{
    QJsonObject result;
    if (!plugin) {
        return result;
    }
    // metaObject() 是虚函数：在派生类对象上调用会派发到 moc 生成的派生类 QMetaObject。
    // propertyOffset() 起只取派生类自己声明的 Q_PROPERTY，跳过 QObject::objectName。
    const QMetaObject* mo = plugin->metaObject();
    ParamFormatRegistry* formats = ParamFormatRegistry::instance();
    for (int i = mo->propertyOffset(); i < mo->propertyCount(); ++i) {
        const QMetaProperty p = mo->property(i);
        if (!p.isStored() || !p.isReadable() || !p.isWritable()) {
            continue;
        }
        // 复合类型走用户登记的 ParamFormat<T>；未登记类型由 QJsonValue 直通
        const QJsonValue v = formats->toJson(QString::fromLatin1(p.typeName()),
                                            p.read(plugin));
        if (!v.isUndefined()) {
            result.insert(QString::fromLatin1(p.name()), v);
        }
    }
    // 动态属性：插件不声明 Q_PROPERTY 也能持久化
    const QList<QByteArray> dynamic = plugin->dynamicPropertyNames();
    for (int i = 0; i < dynamic.size(); ++i) {
        const QJsonValue v = QJsonValue::fromVariant(
                    plugin->property(dynamic.at(i).constData()));
        if (!v.isUndefined()) {
            result.insert(QString::fromLatin1(dynamic.at(i)), v);
        }
    }
    return result;
}

void RuntimeConfig::applyPluginArgs(QObject* plugin, const QString& pluginName) const
{
    if (!plugin) {
        return;
    }
    const QJsonObject node = pluginArgs(pluginName);
    const QMetaObject* mo = plugin->metaObject();
    ParamFormatRegistry* formats = ParamFormatRegistry::instance();
    for (QJsonObject::const_iterator it = node.constBegin();
         it != node.constEnd(); ++it) {
        if (it.key() == QStringLiteral("enable")) {
            continue;                            // 启停开关不进属性系统
        }
        QVariant value;
        const int idx = mo->indexOfProperty(it.key().toUtf8().constData());
        if (idx >= 0) {
            // 命中 Q_PROPERTY：按属性类型名查格式器（复合类型由用户特化）
            value = formats->fromJson(QString::fromLatin1(mo->property(idx).typeName()),
                                     it.value());
        } else {
            value = it.value().toVariant();       // 动态属性仍走直通
        }
        if (!value.isValid()) {
            continue;
        }
        // setProperty 命中 Q_PROPERTY 返回 true；未声明的键成为动态属性返回 false，
        // 两者都是有效注入（动态属性会在退出时由 collectPluginArgs 收回写），故静默。
        plugin->setProperty(it.key().toUtf8().constData(), value);
    }
}

void RuntimeConfig::savePluginArgs(QObject* plugin, const QString& pluginName)
{
    if (!plugin || pluginName.isEmpty()) {
        return;
    }
    QJsonObject node = pluginArgs(pluginName);    // 保留 enable 与框架不解释的键
    const QJsonObject props = collectPluginArgs(plugin);
    for (QJsonObject::const_iterator it = props.constBegin();
         it != props.constEnd(); ++it) {
        node.insert(it.key(), it.value());
    }
    if (!node.contains(QStringLiteral("enable"))) {
        node.insert(QStringLiteral("enable"), true);
    }
    m_plugins.insert(pluginName, node);
    writePluginNode(pluginName, node);
}

bool RuntimeConfig::isPluginEnabled(const QString& name, const QJsonObject& metaData) const
{
    // 权限管理属于框架安全边界：不允许通过 enable=false 关闭；
    // 仅界面总开关 ui=false（此时无法创建任何窗口，不存在绕过）时不加载
    if (name == QLatin1String("PermissionPlugin")) {
        if (m_disabledPlugins.contains(name)) {
            qWarning() << "PermissionPlugin 不允许通过 QESRuntime.json 禁用，已强制加载";
        }
        return m_uiEnabled;
    }
    if (m_disabledPlugins.contains(name)) {
        return false;
    }
    if (!m_uiEnabled && metaData.value(QStringLiteral("requiresUi")).toBool(false)) {
        return false;
    }
    return true;
}

} // namespace QES
