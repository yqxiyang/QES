#ifndef FUTUREPROGRESSDIALOG_H
#define FUTUREPROGRESSDIALOG_H

#include <QProgressDialog>
#include <QSharedPointer>
#include <QFutureWatcherBase>

// 并行处理进度窗口
class FutureProgressDialog : public QProgressDialog
{
    Q_OBJECT
public:
    explicit FutureProgressDialog(QWidget *parent = 0);
    virtual ~FutureProgressDialog(void);

    // 绑定并行处理观察类，根据处理状态展示进度条
    void bindFutureWatcher(const QSharedPointer<QFutureWatcherBase> &bindFutureWatcher);
    // 清空绑定的观察类
    void clear(void);

private:
    QSharedPointer<QFutureWatcherBase> m_pBindWatcher;  // 绑定的处理观察类
};

#endif // FUTUREPROGRESSDIALOG_H
