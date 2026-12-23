#ifndef LOGFILEMODEL_H
#define LOGFILEMODEL_H

#include <QAbstractTableModel>
#include "LogFileHelper.h"

// 日志文件数据模型
class LogFileModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum ItemRoleType   // Item数据类型
    {
        eRawStringRole = Qt::UserRole + 100,    // 源数据类型
    };

    explicit LogFileModel(QObject *parent = 0);
    virtual ~LogFileModel(void);

    int rowCount(const QModelIndex &parent) const;
    int columnCount(const QModelIndex &parent) const;
    QVariant data(const QModelIndex &index, int role) const;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const;

    // 取得文件辅助类
    QSharedPointer<LogFileHelper> getFileHelper(void) const;

private:
    // 辅助类数据处理状态变更信号
    Q_SLOT void onProcessChanged(int state);

private:
    QSharedPointer<LogFileHelper> m_pFileHelper;
};

#endif // LOGFILEMODEL_H
