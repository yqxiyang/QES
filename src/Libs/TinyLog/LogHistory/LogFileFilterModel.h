#ifndef LOGFILEFILTERMODEL_H
#define LOGFILEFILTERMODEL_H

#include <QSortFilterProxyModel>
#include "LogFileModel.h"
#include "LogFileFinder.h"

// 日志文件数据过滤模型
class LogFileFilterModel : public QAbstractProxyModel
{
    Q_OBJECT
public:
    explicit LogFileFilterModel(LogFileModel *model, QObject *parent = 0);
    virtual ~LogFileFilterModel(void);

    // 设置源数据模型
    void setSourceModel(LogFileModel *sourceModel);

    // 设置文件过滤正则
    void setFileFilter(const QString &strReg);

    // 源数据和当前数据索引转换
    virtual QModelIndex mapToSource(const QModelIndex &proxyIndex) const;
    virtual QModelIndex mapFromSource(const QModelIndex &sourceIndex) const;

    // 表头数据
    QVariant headerData(int section, Qt::Orientation orientation, int role) const;

    // 数据索引
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const;
    // 数据索引的父节点索引
    QModelIndex parent(const QModelIndex &child) const;
    // 总行数
    virtual int rowCount(const QModelIndex &parent) const;
    // 总列数
    virtual int columnCount(const QModelIndex &parent) const;

protected:
    Q_SLOT void onBeginResetModel(void);
    Q_SLOT void onEndResetModel(void);

private:
    bool            m_bFilterRowEnable;     // 是否允许过滤行, 默认false
    bool            m_bFilterColEnable;     // 是否允许过滤列, 默认false
    QString         m_strReg;               // 正则表达式
    LogFileModel    *m_pModel;              // 源数据模型
    LogFileFinder   *m_pFinder;             // 日志数据查询类
    QList<uint>     m_lstAcceptRow;         // 允许展示的行列表
};

#endif // LOGFILEFILTERMODEL_H
