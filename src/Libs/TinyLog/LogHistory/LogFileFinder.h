#ifndef LOGFILEFINDER_H
#define LOGFILEFINDER_H

#include <QObject>
#include <QSharedPointer>
#include <QtConcurrent>

#include "LogFileHelper.h"
#include "FutureProgressDialog.h"

// 日志文件查询类，提供查询日志文件的接口
class LogFileFinder : public QObject
{
    Q_OBJECT
public:
    typedef QFutureWatcher<QList<uint> >    FutrueWatcher;

    explicit LogFileFinder(QObject *parent = 0);
    virtual ~LogFileFinder(void);

    // 根据查询正则及文件辅助类查询数据行索引
    QList<uint> findInFile(const QString &strReg, const LogFileHelper::Ptr &fileHelper,
                           bool *ok = nullptr);
    // 返回最近的处理结果
    QList<uint> result(void) const;
    // 取得并行处理观察类指针
    QSharedPointer<QFutureWatcherBase> futureWatcher(void) const;

    // 中断查询日志数据
    void cancel(void);

private:
    QSharedPointer<FutrueWatcher>   m_pWatcher;         // 处理状态观察
    QEventLoop                      *m_pWaitLoop;       // 等待循环

    QSharedPointer<FutureProgressDialog>    m_pProgDlg; // 进度窗口
};

#endif // LOGFILEFINDER_H
