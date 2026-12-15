/*******************************************************************************
@Author(renb)
@Project(TinyLog)
@Date(2021-04-01)
@Module(TinyLog)
@File(TinyLogEngine.h)
@Version(V1.0)
@Desc: 提供日志转发引擎，将多个线程的日志信息转发至处理线程进行
--------------------------------------------------------------------------------
@ModifyHistory:
Date        Ver     Author      Desc
********************************************************************************/

#ifndef TINYLOGIMPL_H
#define TINYLOGIMPL_H

#include <QObject>
#include <QThread>
#include <QMultiHash>
#include <QScopedPointer>

#include "TinyLog.h"
#include "LogDefine.h"
#include "LogTask.h"
#include "LogTips.h"
#include "LogConfigReader.h"

class LogWidget;

/*******************************************************************************
@Name: TinyLogEngine 日志处理引擎
@Author(renb)
@Date(2021-04-01)
@Desc: 将多个线程的日志信息转发至处理线程进行
@Association class: TinyLogTask, TinyLogTaskDispatcher
*******************************************************************************/
class TinyLogEngine : public QObject
{
    Q_OBJECT

public:
    explicit TinyLogEngine();
    virtual ~TinyLogEngine();

    // 取得日志实例
    static TinyLogEngine *instance();
    // 取得启动时间
    static QString getStartDateTime();

    // 追加文本日志
    void appendText(int lvl, const QString &info, const QString &strCategory = TL::DefaultCategory);
    // 追加网络日志
    void appendNet(const QByteArray &array, const QString info, const QString &strCategory = TL::NetworkCategory);
    // 追加提示日志
    void appendTip(int lvl, const QString &info);
    // 创建日志窗口
    QWidget* createLogWidget(QWidget *parent, const QString &category);

    // 初始化日志配置
    bool initLogConf(const QString &configPath, QString *strError = nullptr);

    // 取得分类名 category 对应的日志配置
    TL::LogConf getLogConf(const QString &category);
    // 设置分类名 category 对应的日志配置
    void setLogConf(const QString &category, const TL::LogConf &conf, bool internal = false);

    // 提示初始化日志数据
    Q_SIGNAL void sigInitLogItemData(const QHash<int, LogItemData> &hashItemData);
    // 提示初始化日志任务管理
    Q_SIGNAL void sigInitLogTask(const QHash<QString, TL::LogConf> &hashCtgyToConf,
                                 const QHash<int, QString> &hashLvlToStr);

private:
    // 当前日志窗口销毁时从记录中移除
    Q_SLOT void onLogWidDestroyed(QObject *pWid);

    // 移动处理类至线程
    void moveProcessorToThread(QObject *processor);
    // 根据传入的读取类初始化数据
    void initByReader(const LogConfigReader &reader);

private:
    LogConfigReader             m_ConfigReader;         // 配置读取类

    QHash<QString, TL::LogConf> m_hashCategoryToConf;   // 日志分类到配置的映射
    QHash<int, LogItemData>     m_hashLvlToData;        // 存储的日志配置信息
    QMutex                      m_ConfMutex;            // 配置锁

    LogTaskDispatcher           *m_pTaskDispatcher;     // 任务分发处理类
    QThread                     m_WorkThread;           // 实际的日志工作线程

    QScopedPointer<LogTipsMananger> m_pTipsManager;     // 日志提示(弹窗)管理器服务，单独管理

    QMultiHash<QString, LogWidget*> m_hashLogWid;       // 日志窗口映射 QMultiHash<分类，日志窗口>
    QMutex                      m_WidMutex;             // 窗口锁

    Q_DISABLE_COPY(TinyLogEngine)
};

Q_DECLARE_METATYPE(TL::LogConf)
Q_DECLARE_METATYPE(LogItemData)

#endif // TINYLOGIMPL_H
