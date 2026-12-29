#include "LogFileHelper.h"
#include "LogParser.h"

#include <QFile>
#include <QtConcurrent>

struct Cache
{
    int                         m_nMaxCachedSize;  // 缓存大小 默认100
    QQueue<int>                 m_queCached;       // 缓存队列 默认100
    QMap<int, QStringList>      m_mapCached;       // 缓存的数据

    Cache()
        : m_nMaxCachedSize(100)
    {
    }
    ~Cache() = default;

    // 清空数据
    inline void clear()
    {
        m_queCached.clear();
        m_mapCached.clear();
    }

    // 判断是否存在对应行的数据
    inline bool contains(int row)
    {
        return m_mapCached.contains(row);
    }

    // 取得缓存的数据
    inline QStringList value(int row)
    {
        return m_mapCached.value(row);
    }

    // 追加数据，不超过缓冲区
    void appendValue(int row, const QStringList &val)
    {
        m_mapCached.insert(row, val);
        m_queCached.enqueue(row);
        if (m_queCached.size() > m_nMaxCachedSize)
        {
            int rmRow = m_queCached.dequeue();
            m_mapCached.remove(rmRow);
        }
    }
};

class LogFileHelperPrivate
{
    Q_DECLARE_PUBLIC(LogFileHelper)
public:
    // 设置的行类型
    typedef QList<uint> LinesType;

    LogFileHelperPrivate(LogFileHelper *q);
    ~LogFileHelperPrivate();

    // 设置源文件
    bool setSourceFile(const QString &strFilePath);
    // 关闭文件
    bool closeFile();

    // 取得文件中的源数据
    QString getSourceText(int row) const;
    // 初始化源数据
    void parseSourceData();

    LogFileHelper *q_ptr;

    QFile       *m_pSrcFile;    // 源文件
    uchar       *m_pMapAddr;    // 内存映射地址
    LinesType   m_lstLines;     // 存储的行信息
    QFutureWatcher<LinesType>   *m_pWatcher;    // 处理状态观察

    LogParser::Ptr  m_pLogParser;       // 日志解析器
    QString         m_LastError;        // 错误信息

    Cache           m_DataCache;        // 数据缓存
};


LogFileHelperPrivate::LogFileHelperPrivate(LogFileHelper *q)
    : q_ptr(q)
    , m_pMapAddr(nullptr)
{
    m_pSrcFile = new QFile(q_ptr);

    // 初始化处理进度观察类
    m_pWatcher = new QFutureWatcher<LinesType>(q_ptr);
    QObject::connect(m_pWatcher, SIGNAL(finished()), q_ptr, SLOT(onFutureFinished()));

    m_pLogParser = LogParser::Ptr(new LogParser);
}

LogFileHelperPrivate::~LogFileHelperPrivate()
{
    closeFile();
}

bool LogFileHelperPrivate::setSourceFile(const QString &strFilePath)
{
    // 关闭文件
    if (!closeFile())
    {
        return false;
    }

    // 打开文件
    m_pSrcFile->setFileName(strFilePath);
    if (!m_pSrcFile->open(QFile::Text | QFile::ReadOnly))
    {
        m_LastError = m_pSrcFile->errorString();
        return false;
    }

    // 对文件数据进行内存映射
    m_pMapAddr = m_pSrcFile->map(0, m_pSrcFile->size());
    if (nullptr == m_pMapAddr)
    {
        m_LastError = m_pSrcFile->errorString();
        m_pSrcFile->close();
        return false;
    }

    // 初始化源数据
    parseSourceData();

    return true;
}

bool LogFileHelperPrivate::closeFile()
{
    // 停止正在执行的并发处理
    if (m_pWatcher->isRunning() || m_pWatcher->isPaused())
    {
        m_pWatcher->cancel();
    }

    bool bRet = true;
    if (nullptr != m_pMapAddr)
    {
        // 清空数据
        q_func()->clearData();

        // 取消映射
        if (!m_pSrcFile->unmap(m_pMapAddr))
        {
            m_LastError = m_pSrcFile->errorString();
            bRet = false;
        }
        m_pMapAddr = nullptr;
    }

    // 关闭文件
    if (m_pSrcFile->isOpen())
    {
        m_pSrcFile->close();
    }

    return bRet;
}

QString LogFileHelperPrivate::getSourceText(int row) const
{
    if (row < 0 || row >= m_lstLines.size())
    {
        return QString::null;
    }

    // 取得数据
    int offset = 0;
    int len = 0;
    if (0 == row)
    {
        len = m_lstLines.at(row);
    }
    else
    {
        // 调整数据截取范围
        offset = m_lstLines.at(row - 1);
        len = m_lstLines.at(row) - offset;
    }
    // 取得一行数据
    return QString::fromUtf8((const char*)(m_pMapAddr + offset), len);
}

/*!
   \brief 内存映射信息，用于进行map-reduce过程中的信息标注，
        其中保存内存地址及当前进行映射区域的左-右边界，即需要进行计算的内存部分
 */
struct MapInfo
{
    uchar   *pAddr; // 映射地址
    quint64 left;   // 映射地址区域的左边界
    quint64 right;  // 映射地址区域的右边界

    MapInfo(uchar *addr, quint64 l, quint64 r)
        : pAddr(addr)
        , left(l)
        , right(r)
    {
    }

    MapInfo(const MapInfo &other)
        : pAddr(other.pAddr)
        , left(other.left)
        , right(other.right)
    {
    }

    MapInfo& operator =(const MapInfo &other)
    {
        pAddr = other.pAddr;
        left = other.left;
        right = other.right;

        return *this;
    }
};

/*!
   \brief 用于并发处理时执行处理的回调函数
        区别于直接读取，此函数会将无效行去除

   \eaxmple 采样位置示例
        如下，第一次换行符将被第二次换行符替换，因为两次换行符间无有效数据。
   \code
        51 52 53 \n \t \r \n 13 12
                  ↑        ↑
                        记录位置(替换)
   \endcode

   \sa mapLines()
 */
static LogFileHelperPrivate::LinesType mapSimplifiedLines(
        const MapInfo &mapInfo)
{
    LogFileHelperPrivate::LinesType readLines;

    // 首先进行一次计算，减少后续循环每次判断 readLines 是否为空
    quint64 i = mapInfo.left;
    for (; i < mapInfo.right; ++i)
    {
        // 取得换行地址
        if ('\n' == *(mapInfo.pAddr + i))
        {
            // 追加索引
            readLines.append(i);
            --i;
            break;
        }
    }

    bool isEmpty = true;
    for (; i < mapInfo.right; ++i)
    {
        // 判断当前字符是否为间隔字符(用于格式操作)
        if (isEmpty && !QChar::isSpace(*(mapInfo.pAddr + i)))
        {
            // 若不为间隔字符，标记存在数据段内容
            isEmpty = false;
        }

        // 取得换行地址
        if ('\n' == *(mapInfo.pAddr + i))
        {
            if (isEmpty)
            {
                // 将尾部数据调整为新的换行符位置
                readLines.last() = i;
            }
            else
            {
                // 追加索引
                readLines.append(i);
                isEmpty = true;
            }
        }
    }
    return readLines;
}

/*!
   \brief 用于将文件行信息并行数据合并的回调函数
   \note 可能存在两次数据合并间存在无效数据行
 */
static void reduceLines(LogFileHelperPrivate::LinesType &count,
        const LogFileHelperPrivate::LinesType &lines)
{
    count << lines;
}

/*!
   \brief 处理源文件数据，获取文件总的行信息
 */
void LogFileHelperPrivate::parseSourceData()
{
    // 若上一处理仍在进行中，终止操作
    if (m_pWatcher->isRunning() || m_pWatcher->isPaused())
    {
        m_pWatcher->cancel();
    }

    quint64 fileSize = m_pSrcFile->size();

    // 将需要计算的部分拆分
    QList<MapInfo>  lstCalcRange;
    // 每段大致为5MB
    static const int sc_n = 5 * 1024 * 1024;
    int nMapCount = (fileSize / sc_n) + 1;

    // 将计算区域拆分
    for (int i = 0; i < nMapCount; ++i)
    {
        quint64 left = fileSize * ((double)i / nMapCount);
        quint64 right = fileSize * (((double)i + 1) / nMapCount);

        // 追加需要计算的区域
        lstCalcRange.append(MapInfo(m_pMapAddr, left, right));
    }

    // 并发处理
    QFuture<LinesType> future = QtConcurrent::mappedReduced<LinesType>(
                lstCalcRange, mapSimplifiedLines, reduceLines,
                QtConcurrent::OrderedReduce);

    // 设置观察的并发状态
    m_pWatcher->setFuture(future);
}

/// LogFileHelperPrivate end.


LogFileHelper::LogFileHelper(QObject *parent)
    : AbstractFileHelper(parent)
    , d_ptr(new LogFileHelperPrivate(this))
{
}

LogFileHelper::~LogFileHelper(void)
{
//    d_func()->closeFile();
}

/*!
   \reimp
   \brief 取得 \c row 行 \c column 列所在的文本数据
 */
QString LogFileHelper::textAt(int row, int column)
{
    Q_D(LogFileHelper);

    // 行数据
    QStringList rowData;

    // 判断缓存是否存在数据
    if (d->m_DataCache.contains(row))
    {
        // 取得列数据
        rowData = d->m_DataCache.value(row);
    }
    else
    {
        // 取得匹配字串
        QString rawText = d->getSourceText(row);
        // 解析数据取得行信息
        rowData = d->m_pLogParser->parseString(rawText);

        // 追加进缓存
        d->m_DataCache.appendValue(row, rowData);
    }

    // 返回数据
    if (0 <= column && column < rowData.size())
    {
        return rowData.at(column);
    }
    else
    {
        return QString();
    }
}

/*!
   \reimp
   \brief 返回文件中的总行数
 */
quint32 LogFileHelper::rowCount(void) const
{
    return d_func()->m_lstLines.count();
}

quint32 LogFileHelper::columnCount(void) const
{
    return d_func()->m_pLogParser->childPatternCount();
}

QStringList LogFileHelper::columnHeaderText(void) const
{
    return d_func()->m_pLogParser->getChildPatternText();
}

/*!
   \brief 取得列 \col 对应的文本信息
 */
QString LogFileHelper::columnTextAt(int col) const
{
    const QStringList &colLst = columnHeaderText();
    if (0 <= col && col < colLst.size())
    {
        return colLst.at(col);
    }
    else
    {
        return QString::null;
    }
}

QString LogFileHelper::getSourceText(int row) const
{
    Q_D(const LogFileHelper);
    return d->getSourceText(row);
}

/*!
   \brief  \c pattern
 */
void LogFileHelper::setPattern(const QString &pattern)
{
    // 提示数据进行变更
    Q_EMIT sigProcessStateChanged(eProcessing);

    // 设置匹配子串
    d_func()->m_pLogParser->setPattern(pattern);

    Q_EMIT sigProcessStateChanged(eFinished);
}

/*!
   \brief 设置源文件，根据传入的文件路径 \c strFilePath 打开并读取文件数据，
        对文件数据进行
 */
bool LogFileHelper::setSourceFile(const QString &strFilePath)
{
    Q_D(LogFileHelper);
    return d->setSourceFile(strFilePath);
}

bool LogFileHelper::setPatternAndFile(const QString &pattern, const QString &strFilePath)
{
    Q_D(LogFileHelper);
    // 设置匹配子串
    d->m_pLogParser->setPattern(pattern);
    return d->setSourceFile(strFilePath);
}

/*!
   \brief 清空数据内容，在关闭文件时自动执行
   \sa closeFile()
 */
bool LogFileHelper::closeFile(void)
{
    Q_D(LogFileHelper);
    return d->closeFile();
}

/*!
   \brief 清空数据内容，在关闭文件时自动执行
   \sa closeFile()
 */
void LogFileHelper::clearData(void)
{
    Q_D(LogFileHelper);
    // 提示数据进行变更
    Q_EMIT sigProcessStateChanged(eProcessing);

    // 清空数据
    d->m_lstLines.clear();
    d->m_DataCache.clear();

    Q_EMIT sigProcessStateChanged(eFinished);
}

/*!
   \brief 处理完成后变更数据，向外发送处理完成信号
   \sa sigProcessStateChanged()
 */
void LogFileHelper::onFutureFinished(void)
{
    Q_D(LogFileHelper);
    // 提示数据进行变更
    Q_EMIT sigProcessStateChanged(eProcessing);

    // 更新数据
    d->m_lstLines = d->m_pWatcher->result();

    Q_EMIT sigProcessStateChanged(eFinished);
}

/*!
   \brief 返回文件处理的最后错误信息
 */
QString LogFileHelper::lastError(void) const
{
    return d_func()->m_LastError;
}
