/*******************************************************************************
@Author(renb)
@Project(TinyLog)
@Date(2021-04-01)
@Module(TinyLog)
@File(LogWidget.h)
@Version(V1.0)
@Desc: 日志界面控件，用于界面更新展示文本日志。
--------------------------------------------------------------------------------
@ModifyHistory:
Date        Ver     Author      Desc
2021.__.__  V_._    <>          <>
********************************************************************************/

#ifndef LOGWIDGET_H
#define LOGWIDGET_H

#include <QFrame>
#include <QDateTime>
#include <QAbstractTableModel>

#include "LogDefine.h"

class QTableView;

// 日志界面数据，保存日志信息
struct LogMessage
{
    typedef QSharedPointer<LogMessage> Ptr;

    QDateTime   m_DateTime;     // 日期时间
    int         m_nLevel;       // 日志等级
    QString     m_strMessage;   // 日志信息

    LogMessage(QDateTime dat, int lvl, QString msg) : m_DateTime(dat), m_nLevel(lvl), m_strMessage(msg) {}
};

// 日志模型
class LogModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    // 数据行类型
    enum Column
    {
        DateTime,
        Level,
        Message,
        ColumnCount
    };

    explicit LogModel(QObject *parent = nullptr);
    virtual ~LogModel();

    // 返回模型数据
    virtual int rowCount(const QModelIndex &parent = QModelIndex()) const;
    virtual int columnCount(const QModelIndex &parent = QModelIndex()) const;
    virtual QVariant data(const QModelIndex &index, int role) const;
    virtual QVariant headerData(int section, Qt::Orientation orientation, int role) const;

    // 追加日志
    void addMessage(QDateTime date, int lvl, const QString &msg);
    // 清空日志
    Q_SLOT void clear();

    // 设置允许的最大数据行数
    void setMaxCount(int count);
    inline int getMaxCount() const { return m_nMaxCount; }

    // 重置日志配置
    void resetLogItemData(const QHash<int, LogItemData> &hashLvlToData);

protected:
    // 校验数据总行数
    void checkLimit();

private:
    int     m_nMaxCount;                        // 允许的最大数据行数
    QList<LogMessage::Ptr>  m_lstMsgData;       // 日志记录信息
    QHash<int, LogItemData> m_hashLvlToData;    // 日志Item数据，用于不同类型的日志
};

// 日志构件
class LogWidget : public QFrame
{
    Q_OBJECT

    // 日志分类
    Q_PROPERTY(QString category READ getCategory WRITE setCategory)
    // 允许的最大行数
    Q_PROPERTY(int maxRowCount READ getMaxRowCount WRITE setMaxRowCount)
    // 背景颜色
    Q_PROPERTY(QColor baseColor READ baseColor WRITE setBaseColor)
    // 交替背景颜色
    Q_PROPERTY(QColor alternateBaseColor READ alternateBaseColor WRITE setAlternateBaseColor)

public:
    explicit LogWidget(QWidget *parent = 0);
    virtual ~LogWidget();

    // 设置/取得当前日志分类
    inline void setCategory(const QString &strCategory) { m_strCategory = strCategory; }
    inline QString getCategory() const { return m_strCategory; }

    // 设置/取得允许的最大行数
    inline void setMaxRowCount(int nCount) { m_pModel->setMaxCount(nCount); }
    inline int getMaxRowCount() const { return m_pModel->getMaxCount(); }

    // 取得/设置基础背景颜色
    QColor baseColor() const;
    void setBaseColor(const QColor &color);
    // 取得/设置交替背景颜色
    QColor alternateBaseColor() const;
    void setAlternateBaseColor(const QColor &color);

    // 初始化日志配置数据
    Q_SLOT void onInitLogItemData(const QHash<int, LogItemData> &hashLvlToData);
    // 拷贝数据
    Q_SLOT void onCopySelect();

protected:
    // 捕获用户事件
    virtual void customEvent(QEvent *e);

private:
    // 初始化
    void init();

private:
    QString     m_strCategory;      // 日志分类

    QTableView  *m_pCtxTableView;   // 日志展示表格
    LogModel    *m_pModel;          // 日志模型

    QAction     *m_pClearAction;    // 清空动作;
    QAction     *m_pCopyAction;     // 拷贝数据动作;
};

#endif // LOGWIDGET_H
