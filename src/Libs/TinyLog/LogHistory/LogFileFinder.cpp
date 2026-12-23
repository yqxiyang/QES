#include "LogFileFinder.h"

struct FindInfo
{
    LogFileHelper::Ptr  fileHelper;     // 文件辅助类
    quint64             top;            // 行上边界
    quint64             bottom;         // 行下边界
    QRegExp             reg;            // 匹配正则

    FindInfo(const LogFileHelper::Ptr &helper, quint64 t, quint64 b, const QRegExp &r)
        : fileHelper(helper)
        , top(t)
        , bottom(b)
        , reg(r)
    {
    }

    FindInfo(const FindInfo &other)
        : fileHelper(other.fileHelper)
        , top(other.top)
        , bottom(other.bottom)
        , reg(other.reg)
    {
    }

    FindInfo& operator =(const FindInfo &other)
    {
        fileHelper = other.fileHelper;
        top = other.top;
        bottom = other.bottom;
        reg = other.reg;

        return *this;
    }
};

/*!
   \brief 对传入的文件信息进行处理，取得每一行的匹配信息，
        匹配的行将保存并返回。
 */
static QList<uint> mapFindRows(const FindInfo &findInfo)
{
    QList<uint> findRows;

    for (quint64 i = findInfo.top; i < findInfo.bottom; ++i)
    {
        // 取得行数据
        QString rowText = findInfo.fileHelper->getSourceText(i);
        // 判断行数据是否匹配正则表达式
        if (-1 != findInfo.reg.indexIn(rowText))
        {
            findRows << i;
        }
    }

    return findRows;
}

/*!
   \brief 用于将文件行信息并行数据合并的回调函数
 */
static void reduceRows(QList<uint> &count, const QList<uint> &lines)
{
    count << lines;
}



LogFileFinder::LogFileFinder(QObject *parent)
    : QObject(parent)
{
    m_pWatcher = QSharedPointer<FutrueWatcher>(new FutrueWatcher, &FutrueWatcher::deleteLater);
    m_pWaitLoop = new QEventLoop(this);
    connect(m_pWatcher.data(), SIGNAL(finished()), m_pWaitLoop, SLOT(quit()));
    connect(m_pWatcher.data(), SIGNAL(canceled()), m_pWaitLoop, SLOT(quit()));

    m_pProgDlg = QSharedPointer<FutureProgressDialog>(new FutureProgressDialog, &FutureProgressDialog::deleteLater);
    m_pProgDlg->bindFutureWatcher(m_pWatcher);
}

LogFileFinder::~LogFileFinder(void)
{
    m_pWaitLoop->quit();
    if (!m_pWatcher->isFinished())
    {
        m_pWatcher->cancel();
    }
}

/*!
   \brief 在文件中查询匹配正则表达式 \a strReg 的数据，通过 \a fileHelper 获取文件信息。

   \note 会通过QEventLoop等待并行处理完成。
 */
QList<uint> LogFileFinder::findInFile(const QString &strReg,
        const LogFileHelper::Ptr &fileHelper, bool *ok)
{
    //! \modified 20210127 若之前的数据正在查询，添加停止指令
    if (m_pWatcher->isRunning())
    {
        m_pWatcher->cancel();
        m_pWatcher->waitForFinished();
    }

    // 查询表达式
    QRegExp reg(strReg);

    int rowCount = fileHelper->rowCount();
    // 将需要计算的部分拆分
    QList<FindInfo> lstCalcRange;
    static const int sc_nMapSize = 10000;
    // 每 sc_nMapSize 行数据进行拆分
    int nMapCount = (rowCount / sc_nMapSize) + 1;

    // 将计算区域拆分
    for (int i = 0; i < nMapCount; ++i)
    {
        quint64 top = rowCount * ((double)i / nMapCount);
        quint64 bottom = rowCount * (((double)i + 1) / nMapCount);

        // 追加需要计算的区域
        lstCalcRange.append(FindInfo(fileHelper, top, bottom, reg));
    }

    QFuture<QList<uint> > future = QtConcurrent::mappedReduced<QList<uint> >(
                lstCalcRange, mapFindRows, reduceRows,
                QtConcurrent::OrderedReduce);

    m_pWatcher->setFuture(future);

    // 等待处理完成
    m_pWaitLoop->exec();

    m_pWatcher->waitForFinished();

    // 判断处理是否完成，被cancel的处理也会返回
    if (m_pWatcher->isFinished())
    {
        if (nullptr != ok)
        {
            *ok = true;
        }

        return m_pWatcher->result();
    }
    else
    {
        if (nullptr != ok)
        {
            *ok = false;
        }

        return QList<uint>();
    }
}

/*!
   \brief 返回最近的处理结果
 */
QList<uint> LogFileFinder::result(void) const
{
    return m_pWatcher->result();
}

/*!
   \brief 取得并行处理观察类指针
 */
QSharedPointer<QFutureWatcherBase> LogFileFinder::futureWatcher(void) const
{
    return m_pWatcher.staticCast<QFutureWatcherBase>();
}

/*!
   \brief 中断查询日志数据
 */
void LogFileFinder::cancel(void)
{
    if (m_pWatcher->isRunning())
    {
        m_pWatcher->cancel();
    }
}
