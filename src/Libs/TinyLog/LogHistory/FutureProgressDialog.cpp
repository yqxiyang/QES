#include "FutureProgressDialog.h"

FutureProgressDialog::FutureProgressDialog(QWidget *parent) :
    QProgressDialog(parent)
{
}

FutureProgressDialog::~FutureProgressDialog(void)
{
    clear();
}

/*!
   \brief 绑定并行处理观察类 \c bindWatcher , 并行处理状态变更时展示进度信息
 */
void FutureProgressDialog::bindFutureWatcher(const QSharedPointer<QFutureWatcherBase> &bindWatcher)
{
    if (m_pBindWatcher)
    {
        disconnect(m_pBindWatcher.data(), SIGNAL(started()),
                   this, SLOT(open()));
        disconnect(m_pBindWatcher.data(), SIGNAL(finished()),
                   this, SLOT(cancel()));
        disconnect(m_pBindWatcher.data(), SIGNAL(progressRangeChanged(int,int)),
                   this, SLOT(setRange(int,int)));
        disconnect(m_pBindWatcher.data(), SIGNAL(progressValueChanged(int)),
                   this, SLOT(setValue(int)));

        disconnect(this, SIGNAL(canceled()),
                   m_pBindWatcher.data(), SLOT(cancel()));
    }

    m_pBindWatcher = bindWatcher;

    if (m_pBindWatcher)
    {
        connect(m_pBindWatcher.data(), SIGNAL(started()),
                this, SLOT(open()));
        connect(m_pBindWatcher.data(), SIGNAL(finished()),
                this, SLOT(cancel()));
        connect(m_pBindWatcher.data(), SIGNAL(progressRangeChanged(int,int)),
                this, SLOT(setRange(int,int)));
        connect(m_pBindWatcher.data(), SIGNAL(progressValueChanged(int)),
                this, SLOT(setValue(int)));

        connect(this, SIGNAL(canceled()),
                m_pBindWatcher.data(), SLOT(cancel()));
    }
}

/*!
   \brief 清空绑定的并行处理观察类，类似于 bindFutureWatcher(nullptr)
   \sa bindFutureWatcher()
 */
void FutureProgressDialog::clear(void)
{
    bindFutureWatcher(QSharedPointer<QFutureWatcherBase>());
}

