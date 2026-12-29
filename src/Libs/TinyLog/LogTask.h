/*******************************************************************************
@Author(renb)
@Project(TinyLog)
@Date(2021-04-01)
@Module(TinyLog)
@File(LogTask.h)
@Version(V1.0)
@Desc: 提供日志分发的各项日志事件及处理日志事件保存日志信息的任务类
--------------------------------------------------------------------------------
@ModifyHistory:
Date        Ver     Author      Desc
********************************************************************************/

#ifndef LOGTASK_H
#define LOGTASK_H

#include <QObject>
#include <QFile>
#include <QEvent>
#include <QMutex>
#include <QDateTime>

#include "TinyLog.h"
#include "LogDefine.h"

// 日期格式
extern const QString sc_strDateTimeFormat;
// 日志等级文本转换
extern const char *sc_LevelText[TL::LevelCount];

// 取得默认的文本配置
extern TL::LogConf getDefaultConf();
extern TL::LogConf getNetworkConf();

/*******************************************************************************
@Name: TextLogEvent 文本日志事件
@Author(renb)
@Date(2021-04-10)
@Desc: 记录文本日志，包括分类、等级、信息、时间
@Association class:
*******************************************************************************/
class TextLogEvent : public QEvent
{
public:
    explicit TextLogEvent(int lvl, const QString &msg, const QString &ctgy);
    virtual ~TextLogEvent();

    // 取得文本日志
    QByteArray getLogData();

    // 取得日志分类
    inline QString getCategory() const { return m_strCategory; }
    // 取得日志触发时间
    inline QDateTime getDateTime() const { return m_DateTime; }
    // 取得日志等级
    inline int getLevel() const { return m_nLevel; }
    // 取得日志信息
    inline QString getMessage() const { return m_strMessage; }

private:
    QString     m_strCategory;  // 日志分类
    int         m_nLevel;       // 日志等级
    QString     m_strMessage;   // 日志信息
    QDateTime   m_DateTime;     // 日志时间(放置最后，获取处理后的准确时间)
};
/// TextLogEvent


/*******************************************************************************
@Name: NetLogEvent 网络日志事件
@Author(renb)
@Date(2021-04-10)
@Desc: 记录网络日志，包括分类、网络数据[HEX]、信息、时间
@Association class:
*******************************************************************************/
class NetLogEvent : public QEvent
{
public:
    explicit NetLogEvent(const QByteArray &dat, const QString &inf, const QString &ctgy);
    virtual ~NetLogEvent();

    // 取得网络日志
    QByteArray getLogData();

    // 取得日志分类
    inline QString getCategory() const { return m_strCategory; }
    // 取得日志触发时间
    inline QDateTime getDateTime() const { return m_DateTime; }
    // 取得日志数据[HEX]
    inline QByteArray getData() const { return m_Data; }
    // 取得日志信息
    inline QString getInfo() const { return m_strInfo; }

private:
    QString     m_strCategory;  // 日志分类
    QByteArray  m_Data;         // 日志网络数据
    QString     m_strInfo;      // 日志信息
    QDateTime   m_DateTime;     // 日志时间(放置最后，获取处理后的准确时间)
};
/// NetLogEvent


/*******************************************************************************
@Name: TipLogEvent 弹出日志事件
@Author(renb)
@Date(2021-05-10)
@Desc: 弹出展示日志信息
@Association class:
*******************************************************************************/
class TipLogEvent : public QEvent
{
public:
    explicit TipLogEvent(int lvl, const QString &msg, int tmo = 1000);
    virtual ~TipLogEvent();

    // 取得日志等级
    inline int getLevel() const { return m_nLevel; }
    // 取得日志信息
    inline QString getMessage() const { return m_strMessage; }
    // 取得日志超时信息
    inline int getTimeout() const { return m_nTimeout; }

private:
    int         m_nLevel;       // 日志等级
    QString     m_strMessage;   // 日志信息
    int         m_nTimeout;     // 超时时间
};
/// TipLogEvent


/*******************************************************************************
@Name: LogTask 日志任务
@Author(renb)
@Date(2021-04-01)
@Desc: 日志任务，用于存储数据至文件
@Association class:
*******************************************************************************/
class LogTask : public QObject
{
    Q_OBJECT
    // 日志分类
    Q_PROPERTY(QString category MEMBER m_strCategory)
    // 保存文件路径
    Q_PROPERTY(QString dirPath READ getDirPath WRITE setDirPath)
    // 保存文件名称
    Q_PROPERTY(QString fileName READ getFileName WRITE setFileName)
    // 文件最大大小
    Q_PROPERTY(quint64 maxFileSize MEMBER m_nMaxFileSize)

public:
    explicit LogTask(const TL::LogConf &conf, QObject *parent = nullptr);
    virtual ~LogTask(void);

    // 设置文件配置
    void setLogConf(const TL::LogConf &conf);

    // 取得保存文件路径
    QString getDirPath(void) const;
    // 设置保存文件路径
    void setDirPath(const QString &dirPath);

    // 取得保存文件名称
    QString getFileName(void) const;
    // 设置文件名
    void setFileName(const QString &fileName);

    // 写文件数据
    void write(const QByteArray &data);

    // 转换文本日志事件至写入数据
    void writeTextLog(TextLogEvent *pTextLog, const QHash<int, QString> &lvlInfo);
    // 转换网络日志事件至写入数据
    void writeNetLog(NetLogEvent *pNetLog);

protected:
    // 创建新文件
    void refreshFile(void);
    // 关闭文件
    void close(void);

private:
    QString     m_strCategory;      // 日志分类名
    QString     m_strDirPath;       // 日志文件目录
    QString     m_strFileName;      // 日志文件名称
    quint64     m_nMaxFileSize;     // 日志文件最大大小(分包) 单位: byte 默认: 100MB

    int         m_nFileIndex;       // 文件索引
    QFile       *m_pFile;           // 保存文件

    friend class TinyLogEngine;
};
/// LogTask


/*******************************************************************************
@Name: LogTaskDispatcher 日志任务管理分发类
@Author(renb)
@Date(2021-06-23)
@Desc: 分发日志信息
@Association class: TinyLogTask
*******************************************************************************/
class LogTaskDispatcher : public QObject
{
    Q_OBJECT
public:
    explicit LogTaskDispatcher(QObject *parent = nullptr);
    virtual ~LogTaskDispatcher(void);

    // 初始化日志处理
    Q_SLOT void onInitLogTask(const QHash<QString, TL::LogConf> &hashCtgyToConf,
                              const QHash<int, QString> &hashLvlToStr);

    // 添加日志处理，若已存在，将会更新配置
    Q_SLOT void addLogTask(const QString &category, const TL::LogConf &conf);
    // 移除任务处理类
    Q_SLOT void rmLogTask(const QString &category);

protected:
    // 通过用户事件函数捕获日志事件
    virtual void customEvent(QEvent *e);
    // 创建并插入日志处理类
    LogTask *createAndInsertLogTask(const TL::LogConf &conf);

private:
    QHash<QString, LogTask*>    m_hashCategoryToTask;   // QHash<分类名, 任务>
    QHash<int, QString>         m_hashLvlToStr;         // QHash<日志等级, 等级文本>
};
/// LogTaskDispatcher

#endif // LOGTASK_H
