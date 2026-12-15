#ifndef LOGFILEHELPER_H
#define LOGFILEHELPER_H

#include "AbstractFileHelper.h"

class LogFileHelperPrivate;
// 日志文件处理辅助类
class LogFileHelper : public AbstractFileHelper
{
    Q_OBJECT
public:
    typedef QSharedPointer<LogFileHelper> Ptr;

    explicit LogFileHelper(QObject *parent = 0);
    virtual ~LogFileHelper(void);

    // 取得在文件row行column列的数据
    virtual QString textAt(int row, int column);
    // 返回文件总行数
    virtual quint32 rowCount(void) const;
    // 返回文件总列数
    virtual quint32 columnCount(void) const;

    // 返回列表头文本
    QStringList columnHeaderText(void) const;
    // 返回列col的表头文本
    QString columnTextAt(int col) const;

    // 取得源文本数据
    QString getSourceText(int row) const;

    // 设置匹配字符串
    void setPattern(const QString &pattern);
    // 设置源文件
    bool setSourceFile(const QString &strFilePath);
    // 设置匹配字符串及文件
    bool setPatternAndFile(const QString &pattern, const QString &strFilePath);

    // 关闭文件
    bool closeFile(void);
    // 清空数据
    void clearData(void);

    // 最后的错误信息
    QString lastError(void) const;

    // 处理完成
    Q_SLOT void onFutureFinished(void);

private:
    QScopedPointer<LogFileHelperPrivate> d_ptr;

    Q_DECLARE_PRIVATE(LogFileHelper)
    Q_DISABLE_COPY(LogFileHelper)
};

#endif // LOGFILEHELPER_H
