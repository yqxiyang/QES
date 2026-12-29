#ifndef ABSTRACTFILEHELPER_H
#define ABSTRACTFILEHELPER_H

#include <QObject>
#include <QSharedPointer>

class AbstractFileHelper : public QObject
{
    Q_OBJECT
public:
    typedef QSharedPointer<AbstractFileHelper> Ptr;

    enum ProcessState   // 当前处理状态(对大量数据，进行异步处理)
    {
        eProcessing,    // 处理中
        eFinished,      // 处理完成
    };

    explicit AbstractFileHelper(QObject *parent = 0);
    virtual ~AbstractFileHelper(void) = default;

    // 取得在文件row行column列的数据
    virtual QString textAt(int row, int column = 0) = 0;
    // 返回文件总行数
    virtual quint32 rowCount(void) const = 0;
    // 返回文件总列数
    virtual quint32 columnCount(void) const = 0;

    // 发布处理状态变更信号
    Q_SIGNAL void sigProcessStateChanged(int state);
};

#endif // ABSTRACTFILEHELPER_H
