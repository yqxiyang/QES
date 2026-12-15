#include "LogTask.h"

#include <QDir>
#include <QFileInfo>
#include <QApplication>

#include "TinyLogEngine.h"

#define TL_DEBUG
#include <QDebug>

#ifdef TL_DEBUG
#   define TLDebug qDebug
#else
#   define TLDebug if (false) qDebug
#endif

// 内部公用变量
const QString sc_strDateTimeFormat = "yyyy-MM-dd_HH-mm-ss zzz ";
const char *sc_LevelText[TL::LevelCount] = {"调试 ", "信息 ", "警告 ", "严重 "};
// 字段分隔符
const char sc_cFieldSeparator = '\t';

const QString PatternApp        = "%{app}";
const QString PatternDate       = "%{date}";
const QString PatternCategory   = "%{category}";
const QString PatternNum        = "%{num}";

TL::LogConf getDefaultConf()
{
    static TL::LogConf conf;
    if (conf.m_strCategory.isEmpty())
    {
        conf.m_strCategory = TL::DefaultCategory;
        conf.m_strDirPath = qApp->applicationDirPath() + QDir::separator() + "Log" + QDir::separator() + PatternDate;
        conf.m_strFileName = "%{date}_%{category}.log";
    }

    return conf;
}

TL::LogConf getNetworkConf()
{
    static TL::LogConf conf;
    if (conf.m_strCategory.isEmpty())
    {
        conf.m_strCategory = TL::NetworkCategory;
        conf.m_strDirPath = qApp->applicationDirPath() + QDir::separator() + "Log" + QDir::separator() + PatternDate;
        conf.m_strFileName = "%{date}_%{category}.dat";
    }

    return conf;
}


/*!
   \brief 将原始的 \a bytes Hex数据转换为文本数据
        例如 \l{ 0F 00 01 ... }
 */
QByteArray convertHex2Text(const QByteArray &bytes)
{
    QByteArray hex(bytes.size() * 3, Qt::Uninitialized);
    char *hexData = hex.data();
    const uchar *data = reinterpret_cast<const uchar *>(bytes.data());
    for (int i = 0; i < bytes.size(); ++i) {
        // 写高字节
        int j = (data[i] >> 4) & 0xf;
        if (j <= 9)
            hexData[i*3] = (j + '0');
         else
            hexData[i*3] = (j + 'A' - 10);

        // 写低字节
        j = data[i] & 0xf;
        if (j <= 9)
            hexData[i*3+1] = (j + '0');
         else
            hexData[i*3+1] = (j + 'A' - 10);

        // 写空格
        hexData[i*3+2] = ' ';
    }
    return hex;
}


/*!
   \enum LogEventType
    日志事件类型, 拓展自 \b{QEvent::EventType} 。

   \value TextLog
        文本日志
   \value NetLog
        网络日志
   \value TipLog
        提示框日志
 */

/*!
   \class TextLogEvent
   \inmodule TinyLogModule
   \brief 文本日志事件，日志类型为 LogEventType::TextLog 。

   \ingroup LogEventList
 */

/*!
   \brief 构造函数, 记录日志等级 \a lvl 和日志信息 \a msg
 */
TextLogEvent::TextLogEvent(int lvl, const QString &msg, const QString &ctgy)
    : QEvent((QEvent::Type)TextLog)
    , m_strCategory(ctgy)
    , m_nLevel(lvl)
    , m_strMessage(msg)
    , m_DateTime(QDateTime::currentDateTime())
{
}

/*!
   \brief 析构函数
 */
TextLogEvent::~TextLogEvent()
{
}

/*!
   \brief 根据文本日志事件存储的信息返回一行日志, 用于保存日志。

   格式为 [dateTime] \t [level] \t [message] \t LF
 */
QByteArray TextLogEvent::getLogData()
{
    QByteArray logData;

    logData.append(m_DateTime.toString(sc_strDateTimeFormat).toUtf8());
    logData.append(sc_cFieldSeparator);

    logData.append(sc_LevelText[m_nLevel]);
    logData.append(sc_cFieldSeparator);

    logData.append(m_strMessage.toUtf8());
    logData.append(sc_cFieldSeparator);
    logData.append('\n');

    return logData;
}

/*!
   \fn QDateTime TextLogEvent::getDateTime() const
   \brief 取得日志触发时间
 */

/*!
   \fn int TextLogEvent::getLevel() const
   \brief 取得日志等级
 */

/*!
   \fn QString TextLogEvent::getMessage() const
   \brief 取得日志信息
 */

/// TextLogEvent


/*!
   \class NetLogEvent
   \inmodule TinyLogModule
   \brief 网络日志事件，日志类型为 LogEventType::NetLog 。

   \ingroup LogEventList
 */

/*!
   \brief 构造函数, 记录日志数据 \a dat, 日志信息 \a inf, 日志分类 ctgy
        数据 \a dat 将在构造时转换为 hex 数据
 */
NetLogEvent::NetLogEvent(const QByteArray &dat, const QString &inf, const QString &ctgy)
    : QEvent((QEvent::Type)NetLog)
    , m_strCategory(ctgy)
    , m_Data(convertHex2Text(dat))
    , m_strInfo(inf)
    , m_DateTime(QDateTime::currentDateTime())
{
}

/*!
   \brief 析构函数
 */
NetLogEvent::~NetLogEvent()
{
}

/*!
   \brief 根据文本日志事件存储的信息返回一行日志, 用于保存日志。

   格式为 [dateTime] \t [info] \t [data] \t LF

   \note 网络数据自动从16进制数据转换为可显示的文本数据，例如 \b{ 0F 00 11 ... }
 */
QByteArray NetLogEvent::getLogData()
{
    QByteArray logData;

    logData.append(m_DateTime.toString(sc_strDateTimeFormat).toUtf8());
    logData.append(sc_cFieldSeparator);

    logData.append(m_strInfo.toUtf8());
    logData.append(sc_cFieldSeparator);

    logData.append(convertHex2Text(m_Data));
    logData.append(sc_cFieldSeparator);
    logData.append('\n');

    return logData;
}

/// NetLogEvent


/*!
   \class TipLogEvent
   \inmodule TinyLogModule
   \brief 提示框日志事件，日志类型为 LogEventType::TipLog 。

   \ingroup LogEventList
 */

/*!
   \brief 构造函数，记录日志等级 \a lvl, 日志信息 \a msg, 超时时间 \a tmo .
 */
TipLogEvent::TipLogEvent(int lvl, const QString &msg, int tmo)
    : QEvent((QEvent::Type)TipLog)
    , m_nLevel(lvl)
    , m_strMessage(msg)
    , m_nTimeout(tmo)
{
}

/*!
   \brief 析构函数
 */
TipLogEvent::~TipLogEvent()
{
}

/*!
   \fn int TipLogEvent::getLevel() const
   \brief 取得日志等级
 */

/*!
   \fn QString TipLogEvent::getMessage() const
   \brief 取得日志信息
 */

/*!
   \fn int TipLogEvent::getTimeout() const
   \brief 取得日志超时信息
 */

/// TipLogEvent


/*!
   \class LogTask
   \inmodule TinyLogModule
   \brief 日志任务类，接收日志事件并将日志数据存储至文件，允许接收
        \l{TextLogEvent}{文本日志事件} 和 \l{NetLogEvent}{网络日志事件}
 */

/*!
   \property TinyLogTask::category
   \brief 用于区分当前日志任务的日志分类
  */

/*!
   \property TinyLogTask::filePath
   \brief 用于存储记录当前日志任务使用的文件路径
  */

/*!
   \brief 构造函数
        传入的 \a conf 用于创建记录文件
 */
LogTask::LogTask(const TL::LogConf &conf, QObject *parent)
    : QObject(parent)
    , m_nMaxFileSize(1024 * 1024 * 100)
    , m_nFileIndex(0)
    , m_pFile(nullptr)
{
    m_strCategory = conf.m_strCategory;

    m_strDirPath = conf.m_strDirPath;
    m_strDirPath.replace(PatternApp, qApp->applicationDirPath());
    m_strDirPath.replace(PatternDate, TinyLogEngine::getStartDateTime());
    m_strDirPath = QFileInfo(m_strDirPath).absoluteFilePath();

    m_strFileName = conf.m_strFileName;
    m_strFileName.replace(PatternDate, TinyLogEngine::getStartDateTime());
    m_strFileName.replace(PatternCategory, m_strCategory);
}

/*!
   \brief 析构函数
 */
LogTask::~LogTask(void)
{
    //TLDebug() << Q_FUNC_INFO;

    close();
}

/*!
   \brief 设置日志配置信息 \a conf
 */
void LogTask::setLogConf(const TL::LogConf &conf)
{
    QString dirPath = conf.m_strDirPath;
    dirPath.replace(PatternApp, qApp->applicationDirPath());
    dirPath.replace(PatternDate, TinyLogEngine::getStartDateTime());
    dirPath = QFileInfo(dirPath).absoluteFilePath();

    QString fileName = conf.m_strFileName;
    fileName.replace(PatternDate, TinyLogEngine::getStartDateTime());
    fileName.replace(PatternCategory, conf.m_strCategory);

    bool needRefresh = false;
    if (m_strCategory != conf.m_strCategory
            || m_strDirPath != dirPath
            || m_strFileName != fileName
            || m_nMaxFileSize != conf.m_nMaxFileSize)
    {
        needRefresh = true;

        m_strCategory   = conf.m_strCategory;
        m_strDirPath    = dirPath;
        m_strFileName   = fileName;
        m_nMaxFileSize  = conf.m_nMaxFileSize;

        m_nFileIndex = 0;
    }

    if (nullptr != m_pFile && needRefresh)
    {
        close();
        refreshFile();
    }
}

/*!
   \brief 取得保存文件路径
 */
QString LogTask::getDirPath(void) const
{
    return m_strDirPath;
}

/*!
   \brief 设置保存文件路径 \a filePath
 */
void LogTask::setDirPath(const QString &dirPath)
{
    QString parseDirPath = dirPath;
    parseDirPath.replace(PatternApp, qApp->applicationDirPath());
    parseDirPath.replace(PatternDate, TinyLogEngine::getStartDateTime());
    parseDirPath = QFileInfo(parseDirPath).absoluteFilePath();

    if (parseDirPath != m_strDirPath)
    {
        m_strDirPath = parseDirPath;

        // 关闭文件并重新创建
        close();
        refreshFile();
    }
}

/*!
   \brief 返回保存的文件名称
 */
QString LogTask::getFileName(void) const
{
    return m_strFileName;
}

/*!
   \brief 设置新的文件名称 \a fileName
 */
void LogTask::setFileName(const QString &fileName)
{
    QString parseFileName = fileName;
    parseFileName.replace(PatternDate, TinyLogEngine::getStartDateTime());
    parseFileName.replace(PatternCategory, m_strCategory);

    if (parseFileName != m_strFileName)
    {
        m_strFileName = parseFileName;
        m_nFileIndex = 0;

        // 关闭文件并重新创建
        close();
        refreshFile();
    }
}

/*!
   \fn void TinyLogTask::sigFilePathChanged(const QString &filePath)
   \brief 发布文件路径变更信号
 */

/*!
   \brief 刷新文件信息，若需要新建或分包文件，将自动创建并打开
 */
void LogTask::refreshFile()
{
    if (nullptr == m_pFile)
    {
        m_pFile = new QFile(this);
    }

    // 判断是否需要新建文件
    if (m_pFile->isOpen() && (m_pFile->size() <= m_nMaxFileSize))
    {
        return;
    }

    close();

    QString fileName = m_strFileName;
    if (0 != m_nFileIndex)
    {
        if (fileName.contains('.'))
        {
            fileName.replace('.', QString("_%1.").arg(m_nFileIndex));
        }
        else
        {
            fileName.append(QString("_%1").arg(m_nFileIndex));
        }
    }
    m_nFileIndex++;

    QString fullPath = m_strDirPath + QDir::separator() + fileName;
    QFileInfo fileInfo(fullPath);

    //如果不存在目录,创建
    QDir dir = fileInfo.dir();
    if (!dir.exists())
    {
        dir.mkpath(fileInfo.absolutePath());
    }

    m_pFile->setFileName(fullPath);
    m_pFile->open(QFile::WriteOnly | QFile::Truncate);
}

/*!
   \brief 向文件中追加数据 \a data 。
 */
void LogTask::write(const QByteArray &data)
{
    refreshFile();

    // 写入数据
    m_pFile->write(data);
    //! \note 每次都追加?
    m_pFile->flush();
}

/*!
   \brief 关闭文件，将在 setFilePath() 及析构时自动调用。
 */
void LogTask::close()
{
    if (nullptr != m_pFile && m_pFile->isOpen())
    {
        m_pFile->flush();
        m_pFile->waitForBytesWritten(100);
        m_pFile->close();

        if (m_pFile->size() == 0)
        {
            m_pFile->remove();
        }
    }
}

/*!
   \brief 根据文本日志事件存储的信息返回一行日志, 用于保存日志。

   格式为 [dateTime] \t [level] \t [message] \t LF
 */
void LogTask::writeTextLog(TextLogEvent *pTextLog, const QHash<int, QString> &lvlInfo)
{
    QByteArray logData;
    // 日志时间
    logData.append(pTextLog->getDateTime().toString(sc_strDateTimeFormat).toUtf8());
    logData.append(sc_cFieldSeparator);
    // 日志等级
    logData.append(lvlInfo.value(pTextLog->getLevel()));
    logData.append(sc_cFieldSeparator);
    // 日志数据
    logData.append(pTextLog->getMessage().toUtf8());
    logData.append(sc_cFieldSeparator);
    logData.append('\n');

    write(logData);
}

/*!
   \brief 根据文本日志事件存储的信息返回一行日志, 用于保存日志。

   格式为 [dateTime] \t [info] \t [data] \t LF

   \note 网络数据自动从16进制数据转换为可显示的文本数据，例如 \b{ 0F 00 11 ... }
 */
void LogTask::writeNetLog(NetLogEvent *pNetLog)
{
    QByteArray logData;
    // 日志时间
    logData.append(pNetLog->getDateTime().toString(sc_strDateTimeFormat).toUtf8());
    logData.append(sc_cFieldSeparator);
    // 日志信息
    logData.append(pNetLog->getInfo().toUtf8());
    logData.append(sc_cFieldSeparator);
    // 日志数据，转换为Hex
    logData.append(pNetLog->getData());
    logData.append(sc_cFieldSeparator);
    logData.append('\n');

    write(logData);
}

/// LogTask


/*!
   \class LogTaskDispatcher
   \inmodule TinyLogModule
   \brief 用于分发日志事件的事件分发类
 */

/*!
   \brief 构造函数
 */
LogTaskDispatcher::LogTaskDispatcher(QObject *parent)
    : QObject(parent)
{
}

/*!
   \brief 析构函数
 */
LogTaskDispatcher::~LogTaskDispatcher(void)
{
}

/*!
   \brief 根据日志分类配置 \a lstConf 和 日志等级信息 \a hashLvlToStr 配置当前的日志数据分发处理类，
        \a lstConf 中当前多余的处理类将被析构，重复的分类配置将被更新，
        新增的配置将创建新的处理类
 */
void LogTaskDispatcher::onInitLogTask(const QHash<QString, TL::LogConf> &hashCtgyToConf,
                                    const QHash<int, QString> &hashLvlToStr)
{
    // 取得初始化中不存在的分类，需要移除
    for (QHash<QString, LogTask*>::iterator itr = m_hashCategoryToTask.begin();
         itr != m_hashCategoryToTask.end();)
    {
        if (!hashCtgyToConf.contains(itr.key()))
        {
            // 释放多余的日志任务类
            itr.value()->deleteLater();
            itr = m_hashCategoryToTask.erase(itr);
        }
        else
        {
            ++itr;
        }
    }

    // 遍历初始化的项
    for (QHash<QString, TL::LogConf>::const_iterator itr = hashCtgyToConf.begin();
         itr != hashCtgyToConf.end(); ++itr)
    {
        // 判断之前是否已创建
        if (m_hashCategoryToTask.contains(itr.key()))
        {
            // 更新日志配置
            m_hashCategoryToTask.value(itr.key())->setLogConf(itr.value());
        }
        else
        {
            // 需要创建新的日志任务类
            (void)createAndInsertLogTask(itr.value());
        }
    }

    // 记录等级信息
    m_hashLvlToStr = hashLvlToStr;
}

/*!
   \brief 添加日志分类 \a category 和日志配置 \a conf 的日志任务，若已存在日志任务，
        将会更新日志配置
 */
void LogTaskDispatcher::addLogTask(const QString &category, const TL::LogConf &conf)
{
    LogTask *pTask = m_hashCategoryToTask.value(category, nullptr);
    if (nullptr == pTask)
    {
        // 创建处理
        (void)createAndInsertLogTask(conf);
    }
    else
    {
        pTask->setLogConf(conf);
    }
}

/*!
   \brief 移除日志分类为 \a category 的日志信息
 */
void LogTaskDispatcher::rmLogTask(const QString &category)
{
    LogTask *pTask = m_hashCategoryToTask.take(category);
    if (nullptr != pTask)
    {
        pTask->deleteLater();
    }
}

/*!
   \brief 接收从 TinyLogEngine 转发的日志事件，将按照日志分类将日志数据记录至对应的文件中。
 */
void LogTaskDispatcher::customEvent(QEvent *e)
{
    switch (int(e->type()))
    {
        case TextLog:
        {
            TextLogEvent *pTextEvt = static_cast<TextLogEvent*>(e);
            LogTask *pTask = m_hashCategoryToTask.value(pTextEvt->getCategory(), nullptr);

            // 未配置的 任务处理类
            if (nullptr == pTask)
            {
                TL::LogConf conf = getDefaultConf();
                conf.m_strCategory = pTextEvt->getCategory();
                pTask = createAndInsertLogTask(conf);
                TinyLogEngine::instance()->setLogConf(pTextEvt->getCategory(), conf, true);
            }
            pTask->writeTextLog(pTextEvt, m_hashLvlToStr);
            break;
        }
        case NetLog:
        {
            NetLogEvent *pNetEvt = static_cast<NetLogEvent*>(e);
            LogTask *pTask = m_hashCategoryToTask.value(pNetEvt->getCategory(), nullptr);

            // 未配置的任务处理类
            if (nullptr == pTask)
            {
                TL::LogConf conf = getNetworkConf();
                conf.m_strCategory = pNetEvt->getCategory();
                pTask = createAndInsertLogTask(conf);
                TinyLogEngine::instance()->setLogConf(pNetEvt->getCategory(), conf, true);
            }
            pTask->writeNetLog(pNetEvt);
            break;
        }
        default:
            break;
    }
}

/*!
   \brief 创建配置为 \a conf 的日志数据处理类并插入到数据记录
 */
LogTask* LogTaskDispatcher::createAndInsertLogTask(const TL::LogConf &conf)
{
    // 需要设置父类为当前分发类
    LogTask *pTask = new LogTask(conf, this);
    pTask->setObjectName(QString("TinyLogTask[%1]").arg(conf.m_strCategory));
    m_hashCategoryToTask.insert(conf.m_strCategory, pTask);

    return pTask;
}

/// LogTaskDispatcher
