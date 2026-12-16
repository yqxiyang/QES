#include "RuntimeConfig.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>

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
    , m_styleFile(QStringLiteral("black"))
{
}

bool RuntimeConfig::load(const QString& filePath)
{
    // 每次加载先恢复默认值：配置缺失/无效时等价于"全部启用"
    m_uiEnabled = true;
    m_styleFile = QStringLiteral("black");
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
    m_styleFile = root.value(QStringLiteral("style"))
                      .toString(QStringLiteral("black")).trimmed();

    const QJsonObject plugins = root.value(QStringLiteral("plugins")).toObject();
    for (QJsonObject::const_iterator it = plugins.constBegin();
         it != plugins.constEnd(); ++it) {
        if (!it.value().toBool(true)) {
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

bool RuntimeConfig::isPluginEnabled(const QString& name, const QJsonObject& metaData) const
{
    if (m_disabledPlugins.contains(name)) {
        return false;
    }
    if (!m_uiEnabled && metaData.value(QStringLiteral("requiresUi")).toBool(false)) {
        return false;
    }
    return true;
}

} // namespace QES
