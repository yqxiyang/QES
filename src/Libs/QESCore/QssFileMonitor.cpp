#include "QssFileMonitor.h"

#include "RuntimeConfig.h"
#include "Log.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>

namespace {

const char* const kStyleNone = "none";

/// 进程内唯一实例，供界面插件读取皮肤列表
QssFileMonitor* g_instance = nullptr;

/// 目录内第一个样式文件（qss 与 css 都认）
QString firstStyleFile(const QString& dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return QString();
    }
    const QStringList files = dir.entryList(
        QStringList() << QStringLiteral("*.css") << QStringLiteral("*.qss"),
        QDir::Files, QDir::Name);
    if (files.isEmpty()) {
        return QString();
    }
    return dir.filePath(files.first());
}

} // namespace

namespace QES {

StyleCatalog::~StyleCatalog()
{
}

StyleCatalog* styleCatalog()
{
    return QssFileMonitor::instance();
}

} // namespace QES

QssFileMonitor::QssFileMonitor(QObject* parent)
    : QFileSystemWatcher(parent)
    , m_shutdown(false)
{
    const QString rootDir = QES::RuntimeConfig::runtimeRoot();
    // 皮肤根目录：<bin>/style，其下每个子目录是一个完整皮肤
    m_styleDir = QDir(rootDir).filePath(QStringLiteral("style"));
    m_configPath = QES::RuntimeConfig::configFilePath();

    connect(this, &QFileSystemWatcher::fileChanged,
            this, &QssFileMonitor::onFileChanged);
    connect(this, &QFileSystemWatcher::directoryChanged,
            this, &QssFileMonitor::onDirectoryChanged);

    // 监听皮肤根目录：新增/删除皮肤目录时能刷新可用列表
    if (QFileInfo(m_styleDir).isDir()) {
        addPath(m_styleDir);
    }

    g_instance = this;
}

QssFileMonitor::~QssFileMonitor()
{
    shutdownMonitor();
    if (g_instance == this) {
        g_instance = nullptr;
    }
}

QssFileMonitor* QssFileMonitor::instance()
{
    return g_instance;
}

void QssFileMonitor::shutdownMonitor()
{
    if (m_shutdown) {
        return;
    }
    m_shutdown = true;

    disconnect(this, nullptr, nullptr, nullptr);
    if (!m_watchedFiles.isEmpty()) {
        removePaths(m_watchedFiles);
        m_watchedFiles.clear();
    }
    if (QFileInfo(m_styleDir).isDir()) {
        removePath(m_styleDir);
    }

    // 先停事件入口，再断文件监听
    QES::Subscriber::shutdown();
}

// ---------------- 目录与列表 ----------------

void QssFileMonitor::setStyleDirectory(const QString& dir)
{
    if (dir.isEmpty() || dir == m_styleDir) {
        return;
    }
    if (QFileInfo(m_styleDir).isDir()) {
        removePath(m_styleDir);
    }
    m_styleDir = dir;
    if (QFileInfo(m_styleDir).isDir()) {
        addPath(m_styleDir);
    }
    emit stylesAvailableChanged();
}

QString QssFileMonitor::styleDirectory() const
{
    return m_styleDir;
}

QStringList QssFileMonitor::availableStyles() const
{
    QDir root(m_styleDir);
    if (!root.exists()) {
        return QStringList();
    }

    // 只有"能解析出样式文件"的子目录才算一个皮肤
    const QStringList dirs = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    QStringList ids;
    for (int i = 0; i < dirs.size(); ++i) {
        if (!skinCssPath(dirs.at(i)).isEmpty()) {
            ids.append(dirs.at(i));
        }
    }
    return ids;
}

QString QssFileMonitor::styleDisplayName(const QString& styleId) const
{
    const QJsonObject meta = skinMeta(styleId);
    QString name = meta.value(QStringLiteral("displayName")).toString().trimmed();
    if (name.isEmpty()) {
        name = meta.value(QStringLiteral("name")).toString().trimmed();
    }
    return name.isEmpty() ? styleId : name;
}

QString QssFileMonitor::styleDescription(const QString& styleId) const
{
    return skinMeta(styleId).value(QStringLiteral("description")).toString().trimmed();
}

QString QssFileMonitor::currentStyle() const
{
    return m_currentStyle;
}

// ---------------- 应用样式 ----------------

bool QssFileMonitor::applyStyle(const QString& styleId, bool persist)
{
    if (m_shutdown) {
        return false;
    }

    const QString trimmed = styleId.trimmed();
    if (trimmed.isEmpty() || trimmed.compare(QLatin1String(kStyleNone), Qt::CaseInsensitive) == 0) {
        clearStyle(persist);
        return true;
    }

    const QString path = skinCssPath(trimmed);
    if (path.isEmpty()) {
        reportError(QStringLiteral("皮肤不存在: %1").arg(trimmed));
        return false;
    }
    return applyFromFile(path, persist, trimmed);
}

bool QssFileMonitor::applyStyleFromConfig()
{
    const QString style = QES::RuntimeConfig::getInstance()->styleFile();
    QES_LOGD("qss config: style=%s dir=%s", style.toUtf8().constData(),
             m_styleDir.toUtf8().constData());
    if (style.trimmed().isEmpty()) {
        clearStyle(false);
        return true;
    }
    return applyStyle(style, false);
}

void QssFileMonitor::clearStyle(bool persist)
{
    if (!qApp->styleSheet().isEmpty()) {
        qApp->setStyleSheet(QString());
    }
    if (!m_currentPath.isEmpty()) {
        removePath(m_currentPath);
        m_watchedFiles.removeAll(m_currentPath);
    }
    m_currentStyle.clear();
    m_currentPath.clear();

    if (persist) {
        writeStyleToConfig(QString::fromLatin1(kStyleNone));
    }
    emit styleChanged(QString());
    post_qssChanged(QString());
}

void QssFileMonitor::reload()
{
    if (m_currentPath.isEmpty()) {
        applyStyleFromConfig();
        return;
    }
    applyFromFile(m_currentPath, false, m_currentStyle);
}

bool QssFileMonitor::applyFromFile(const QString& path, bool persist, const QString& styleId)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        reportError(QStringLiteral("样式文件无法打开: %1").arg(path));
        return false;
    }

    const QByteArray content = file.readAll();
    // 编辑器保存常先截断后写入：读成空内容时保留旧样式，避免界面被刷白
    if (content.trimmed().isEmpty() && !m_currentStyle.isEmpty()) {
        reportError(QStringLiteral("样式内容为空，已保留当前样式: %1").arg(path));
        return false;
    }

    qApp->setStyleSheet(QString::fromUtf8(content));
    QES_LOGD("qss applied: %s (皮肤=%s) bytes=%d", path.toUtf8().constData(),
             styleId.toUtf8().constData(), content.size());

    if (!m_currentPath.isEmpty() && m_currentPath != path) {
        removePath(m_currentPath);
        m_watchedFiles.removeAll(m_currentPath);
    }
    m_currentPath = path;
    m_currentStyle = styleId;

    // 文件被替换后 Qt 会丢掉监听，这里补回
    if (!m_watchedFiles.contains(path) && addPath(path)) {
        m_watchedFiles.append(path);
    }

    if (persist) {
        writeStyleToConfig(m_currentStyle);
    }
    emit styleChanged(m_currentStyle);
    post_qssChanged(m_currentStyle);
    return true;
}

// ---------------- 文件监听 ----------------

void QssFileMonitor::onFileChanged(const QString& path)
{
    if (m_shutdown) {
        return;
    }

    // 当前皮肤文件被改写：热更新样式
    if (path == m_currentPath) {
        if (!QFileInfo::exists(path)) {
            m_watchedFiles.removeAll(path);
            reportError(QStringLiteral("样式文件已被删除: %1").arg(path));
            return;
        }

        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            reportError(QStringLiteral("样式文件无法读取: %1").arg(path));
            return;
        }
        const QByteArray content = file.readAll();
        if (content.trimmed().isEmpty()) {
            // 保存过程中的瞬时空文件，忽略
            return;
        }
        qApp->setStyleSheet(QString::fromUtf8(content));
        post_qssChanged(m_currentStyle);
        return;
    }

    // 其它文件（描述 json / 其它皮肤样式）：皮肤信息可能变了，刷新列表
    emit stylesAvailableChanged();
}

void QssFileMonitor::onDirectoryChanged(const QString& path)
{
    if (m_shutdown) {
        return;
    }
    // Windows 上目录监听可能失效，重新挂上
    if (QFileInfo(path).isDir() && !directories().contains(path)) {
        addPath(path);
    }
    emit stylesAvailableChanged();
}

// ---------------- 事件处理（ON） ----------------

void QssFileMonitor::onQssSwitch(const QString& styleId)
{
    if (m_shutdown) {
        return;
    }
    applyStyle(styleId, true);
}

void QssFileMonitor::onQssReload()
{
    if (m_shutdown) {
        return;
    }
    reload();
}

// ---------------- 内部 ----------------

QString QssFileMonitor::skinCssPath(const QString& styleId) const
{
    if (styleId.isEmpty()) {
        return QString();
    }

    QDir skin(QDir(m_styleDir).filePath(styleId));
    if (!skin.exists()) {
        return QString();
    }

    // 1. json 里显式指定（可带子目录，也可只写文件名）
    const QString style = skinMeta(styleId).value(QStringLiteral("style")).toString().trimmed();
    if (!style.isEmpty()) {
        const QString direct = skin.filePath(style);
        if (QFileInfo::exists(direct)) {
            return direct;
        }
        const QString inQss = skin.filePath(QStringLiteral("qss/") + style);
        if (QFileInfo::exists(inQss)) {
            return inQss;
        }
        return QString();
    }

    // 2. 未指定：qss/ → css/ → 皮肤目录本身
    const QString inQss = firstStyleFile(skin.filePath(QStringLiteral("qss")));
    if (!inQss.isEmpty()) {
        return inQss;
    }
    const QString inCss = firstStyleFile(skin.filePath(QStringLiteral("css")));
    if (!inCss.isEmpty()) {
        return inCss;
    }
    return firstStyleFile(skin.absolutePath());
}

QJsonObject QssFileMonitor::skinMeta(const QString& styleId) const
{
    QDir skin(QDir(m_styleDir).filePath(styleId));
    if (!skin.exists()) {
        return QJsonObject();
    }

    // 约定 <皮肤id>.json，也兼容目录内任意一个 json
    QString jsonPath = skin.filePath(styleId + QStringLiteral(".json"));
    if (!QFileInfo::exists(jsonPath)) {
        const QStringList jsons = skin.entryList(QStringList() << QStringLiteral("*.json"),
                                                QDir::Files, QDir::Name);
        if (jsons.isEmpty()) {
            return QJsonObject();
        }
        jsonPath = skin.filePath(jsons.first());
    }

    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QJsonObject();
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    return document.isObject() ? document.object() : QJsonObject();
}

bool QssFileMonitor::writeStyleToConfig(const QString& styleId)
{
    QJsonObject root;
    QFile file(m_configPath);
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (document.isObject()) {
            root = document.object();
        }
        file.close();
    }
    root.insert(QStringLiteral("style"), styleId);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "QSS 样式无法写回配置:" << m_configPath;
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

void QssFileMonitor::reportError(const QString& message)
{
    qWarning() << "QSS:" << message;
    post_qssError(message);
}
