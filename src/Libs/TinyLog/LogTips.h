/*******************************************************************************
@Author(renb)
@Project(TinyLog)
@Date(2021-05-15)
@Module(TinyLog)
@File(LogTips.h)
@Version(V1.1)
@Desc: 提供日志分发的各项日志事件及处理日志事件保存日志信息的任务类
--------------------------------------------------------------------------------
@ModifyHistory:
Date        Ver     Author      Desc
2021.06.15  V1.1    <renb>      <控件类型从 Qt::Widget 改为 Qt::Tool >
********************************************************************************/

#ifndef LOGTIPS_H
#define LOGTIPS_H

#include <QWidget>
#include <QBasicTimer>
#include <QMutex>
#include <QMap>

#include "TinyLog.h"
#include "LogDefine.h"

// 日志提示控件
class LogTip : public QWidget
{
    Q_OBJECT
public:
    explicit LogTip(TL::Level lvl, const QString &msg,
                    QString title = QString(), int timeout = -1);
    virtual ~LogTip();

    // 显示提示信息
    void showTip();
    // 隐藏提示，将会停止定时
    void hideTip();

    // 提示准备隐藏
    Q_SIGNAL void sigAboutHide(LogTip *pTip);

protected:
    // 触发关闭及超时事件时提示隐藏提示窗口
    virtual void closeEvent(QCloseEvent *e);
    virtual void timerEvent(QTimerEvent *e);

private:
    // 初始化界面
    void init();
    // 设置图标
    void setIcon(TL::Level lvl);

private:
    // 超时时间枚举
    enum TmoType { ForeverTmo = -1, };

    QBasicTimer         m_HideTimer;    // 隐藏定时器

    TL::Level           m_Level;        // 当前日志等级
    QString             m_strMsg;       // 日志信息
    QString             m_Title;        // 标题(日志等级)
    QPixmap             m_Pixmap;       // 提示框图标(日志等级)
};
/// LogTip


/*******************************************************************************
@Name: LogTipsMananger 日志提示管理
@Author(renb)
@Date(2021-05-15)
@Desc: 用于管理日志提示控件，必须位于GUI线程
@Association class:
*******************************************************************************/
class LogTipsMananger : public QObject
{
    Q_OBJECT
public:
    explicit LogTipsMananger();
    virtual ~LogTipsMananger();

    // 显示日志提示
    void showLogTip(TL::Level lvl, const QString &msg);
    // 退出处理，退出所有的提示控件
    void onQuit();

    // 初始化日志配置数据
    Q_SLOT void onInitLogItemData(const QHash<int, LogItemData> &hashCtgyToData);

    // 禁止移动至非GUI线程
    void moveToThread(QThread *thread) = delete;

protected:
    virtual void customEvent(QEvent *e);

private:
    // 日志提示框准备消失时处理
    Q_SLOT void onLogTipHideRequest(LogTip *tip);

    // 调整相对位置
    void adjustTips(int offset = 0);

private:
    QHash<int, LogItemData>     m_hashLvlToData;    // 日志显示配置


    QList<LogTip*>      m_ShowTipLst;               // 展示的记录
    QPoint              m_AvaliablePoint;           // 允许的展示起始点

    QMutex              m_Mutex;                    // 数据锁
};
/// LogTipsMananger

#endif // LOGTIPS_H
