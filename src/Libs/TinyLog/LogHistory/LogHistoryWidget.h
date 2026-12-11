#ifndef LOGHISTORYWIDGET_H
#define LOGHISTORYWIDGET_H

#include <QWidget>
#include <QAbstractItemModel>

namespace Ui {
    class LogHistoryWidget;
}
class QFileSystemModel;
class LogFileModel;
class LogFileFilterModel;

// 日志历史信息控件
class LogHistoryWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString rootPath READ getRootPath WRITE setRootPath)

public:
    explicit LogHistoryWidget(const QString &rootPath, QWidget *parent = 0);
    ~LogHistoryWidget(void);

    void setRootPath(const QString &rootPath);
    QString getRootPath(void) const;

private:
    // 过滤编辑完成处理
    Q_SLOT void onQueryEditFinished(void);
    // 文件列表文件被点击时处理
    Q_SLOT void onFileViewClicked(const QModelIndex &index);
    // 日志列表被点击时触发
    Q_SLOT void onLogTabelClicked(const QModelIndex &index);
    // 信息按键被点击时触发
    Q_SLOT void onInfoBtnClicked(void);

    void init(void);
    // 取得文件的分类号
    QString getFileCategory(const QString &filePath);

private:
    Ui::LogHistoryWidget *ui;
    QString             m_strRootPath;      // 日志文件根目录

    QFileSystemModel    *m_pFileModel;      // 文件模型
    LogFileModel        *m_pLogModel;       // 日志数据模型
    LogFileFilterModel  *m_pFilterModel;    // 过滤模型

    QModelIndex         m_CurIndex;
};

#endif // LOGHISTORYWIDGET_H
