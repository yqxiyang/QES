#include "LogTips.h"

#include <QTimerEvent>
#include <QGridLayout>
#include <QStyle>
#include <QLabel>
#include <QApplication>
#include <QDesktopWidget>

#ifdef Q_OS_WIN
#include <QtWinExtras>
#endif

#include "LogTask.h"

const int c_nTipHeight = 80;
const int c_nTipWidth = 240;
const int c_nIconSize = 24;

// 边界距离
static const int sc_nBottomMargin = 20;
static const int sc_nRightMargin = 20;
static const int sc_nDialogSpacing = 40;

/*!
   \class LogTip
   \inmodule TinyLogModule
   \brief 日志提示框，用于弹窗提示重要信息
 */

/*!
   \brief 构造函数
        根据日志等级 \a lvl 和 \a msg 展示日志信息

        \a title , \a pix 和 \a timeout 是用于显示提示框的专用属性，
        不同日志等级使用不同的配置。
 */
LogTip::LogTip(TL::Level lvl, const QString &msg, QString title, int timeout)
    : QWidget(nullptr)
    , m_Level(lvl)
    , m_strMsg(msg)
    , m_Title(title)
{
    init();

    // 判断是否不停止定时器
    if (ForeverTmo != timeout)
    {
        // 启动定时器
        m_HideTimer.start(timeout, this);
    }
}

/*!
   \brief 析构函数
 */
LogTip::~LogTip()
{

}

/*!
   \brief 初始化界面，设置界面布局
 */
void LogTip::init()
{
    setIcon(m_Level);

    // 设置提示信息大小
    setFixedHeight(c_nTipHeight);
    setFixedWidth(c_nTipWidth);

    // 显示在顶层
    setWindowFlags((windowFlags() | Qt::Tool | Qt::WindowCloseButtonHint
                    | Qt::WindowStaysOnTopHint)
                   & ~Qt::WindowMinMaxButtonsHint);

#ifdef Q_OS_WIN
    QtWin::extendFrameIntoClientArea(this, -1, -1, -1, -1);
    setStyleSheet("LogTip, LogTip * { background: transparent; } ");
#endif
    // 注意对Linux的兼容性
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, false);

    setWindowTitle(m_Title);
    setWindowIcon(m_Pixmap);

    // 设置界面
    //   Title                  X
    //  |-------|----------------|
    //  |  Icon |    Message     |
    //  |-------|                |
    //  |                        |
    //  |------------------------|
    QGridLayout *pMainLayout = new QGridLayout(this);
    pMainLayout->setMargin(0);

    QLabel *pIcon = new QLabel(this);
    pIcon->setObjectName("LogIconLabel");
    pIcon->setPixmap(m_Pixmap);
    pMainLayout->addWidget(pIcon, 0, 0, 1, 0);

//    QLabel *pTitle = new QLabel(m_Title, this);
//    pTitle->setObjectName("LogTitleLabel");
//    pMainLayout->addWidget(pTitle, 0, 1, 1, 1);

    QLabel *pMessage = new QLabel(m_strMsg, this);
    pMessage->setObjectName("LogMessageLabel");
    pMessage->setWordWrap(true);
    pMainLayout->addWidget(pMessage, 0, 1, 1, 2);

    setLayout(pMainLayout);
}

/*!
   \brief 根据日志等级 \a lvl 获取 Qt 内置的图标。
 */
void LogTip::setIcon(TL::Level lvl)
{
    // 获取界面Pixmap
    QStyle *pStyle = QWidget::style();

    QStyle::StandardPixmap pixType = QStyle::SP_MessageBoxInformation;

    switch (lvl)
    {
        case TL::Debug:
            pixType = QStyle::SP_MessageBoxQuestion;
            break;
        case TL::Warning:
            pixType = QStyle::SP_MessageBoxWarning;
            break;
        case TL::Critical:
            pixType = QStyle::SP_MessageBoxCritical;
            break;
        default:
            break;
    }

    m_Pixmap = pStyle->standardPixmap(pixType, 0, this);
}

/*!
   \brief 显示提示框
 */
void LogTip::showTip()
{
    QWidget::show();
}

/*!
   \brief 隐藏提示框
 */
void LogTip::hideTip()
{
    // 停止计时并隐藏
    if (m_HideTimer.isActive())
    {
        m_HideTimer.stop();
    }
    QWidget::hide();
}

/*!
   \fn void LogTip::sigAboutHide(LogTip *pTip)
   \brief 提示当前提示框控件 \a pTip 准备隐藏窗口
 */

/*!
   \brief 捕获关闭事件 \a e , 将发送信号提示框管理类销毁此窗口
 */
void LogTip::closeEvent(QCloseEvent *e)
{
    m_HideTimer.stop();
    // 提示准备隐藏界面
    Q_EMIT sigAboutHide(this);

    QWidget::closeEvent(e);
}

/*!
   \brief 捕获超时事件 \a e , 将发送信号提示管理类销毁此窗口
 */
void LogTip::timerEvent(QTimerEvent *e)
{
    if (e->timerId() == m_HideTimer.timerId())
    {
        m_HideTimer.stop();
        // 提示准备隐藏界面
        Q_EMIT sigAboutHide(this);
    }

    QWidget::timerEvent(e);
}

/// LogTip


/*!
   \class LogTipsMananger
   \inmodule TinyLogModule
   \brief 提示框管理类，维护提示框的生命周期

        用于接收提示框日志事件，对提示框进行布局及展示，超时后自动销毁提示框。
 */

/*!
   \brief 构造函数
 */
LogTipsMananger::LogTipsMananger()
{
    //! \modified 20211208 判断当前App是否GuiApp,若否则不继续进行初始化(不使用LogTask)
    if (qobject_cast<QApplication *>(QCoreApplication::instance()))
    {
        QDesktopWidget *desk = qApp->desktop();
        if (desk)
        {
            QRect deskRect = desk->availableGeometry();
            m_AvaliablePoint.rx() = deskRect.right() - sc_nRightMargin;
            m_AvaliablePoint.ry() = deskRect.bottom() - sc_nBottomMargin;
        }
    }
}

/*!
   \brief 析构函数
        将自动销毁仍存在的提示框
 */
LogTipsMananger::~LogTipsMananger()
{
    onQuit();
}

/*!
   \brief 根据日志等级 \a lvl 和日志信息 \a msg 显示提示框。

        不同等级 \b {TL::Level} 的提示框将使用不同的图标和标题，
        并存在不同的超时时间。
 */
void LogTipsMananger::showLogTip(TL::Level lvl, const QString &msg)
{
    // 取得日志类型数据
    const LogItemData& itemData = m_hashLvlToData[lvl];

    LogTip *pTip = new LogTip(lvl, msg, itemData.m_Name, itemData.m_nTimeout);
    //qDebug() << "日志提示 = " << lvl << "\t超时时间 = " << itemData.m_nTimeout << "\tLogTipsMananger::showLogTip";
    // 使用队列，防止被阻塞
    connect(pTip, SIGNAL(sigAboutHide(LogTip*)),
            this, SLOT(onLogTipHideRequest(LogTip*)), Qt::QueuedConnection);

    m_ShowTipLst.append(pTip);
    // 调整显示位置
    adjustTips(m_ShowTipLst.size() - 1);

    pTip->showTip();
}

/*!
   \fn void LogTipsMananger::moveToThread(QThread *thread)
   \brief 移除moveToThread() 函数，禁止从GUI线程移出。 \a thread unused
 */

/*!
   \brief 捕获 TipLogEvent 事件 \a e ，更新提示框展示
 */
void LogTipsMananger::customEvent(QEvent *e)
{
    if (TipLog == (int)e->type())
    {
        TipLogEvent *tip = static_cast<TipLogEvent *>(e);
        showLogTip((TL::Level)tip->getLevel(), tip->getMessage());
    }
}

/*!
   \brief 当 \a tip 日志提示框请求隐藏
 */
void LogTipsMananger::onLogTipHideRequest(LogTip *tip)
{
    int idx = m_ShowTipLst.indexOf(tip);
    if (-1 != idx)
    {
        m_ShowTipLst.removeAt(idx);
        // 隐藏界面
        tip->hideTip();
        // 移除
        tip->deleteLater();
    }

    // 调整剩下的Tip位置
    adjustTips(idx);
}

/*!
   \brief 退出时执行，销毁仍存在的提示框
 */
void LogTipsMananger::onQuit()
{
    for (LogTip *pTip : m_ShowTipLst)
    {
        pTip->hideTip();
        pTip->deleteLater();
    }
    m_ShowTipLst.clear();
}

/*!
   \brief 根据日志配置 \a hashCtgyToData 重设提示框管理服务
 */
void LogTipsMananger::onInitLogItemData(const QHash<int, LogItemData> &hashCtgyToData)
{
    m_hashLvlToData = hashCtgyToData;
}

/*!
   \brief 从 \a offset 位置开始调整各LogTip位置
 */
void LogTipsMananger::adjustTips(int offset)
{
    QPoint tmpPnt = m_AvaliablePoint;

    if (offset != 0)
    {
        LogTip *pTip = m_ShowTipLst.at(offset - 1);
        if (nullptr != pTip)
        {
            tmpPnt.ry() = pTip->pos().y();
        }
    }

    for (int i = offset; i < m_ShowTipLst.size(); ++i)
    {
        LogTip *pTip = m_ShowTipLst.at(i);

        if (nullptr != pTip)
        {
            // 调整Y轴位置，向上增长
            tmpPnt.ry() -= (pTip->height() + sc_nDialogSpacing);
            tmpPnt.rx() = m_AvaliablePoint.x() - pTip->width();
            pTip->move(tmpPnt);
            pTip->updateGeometry();
        }
    }
}
/// LogTipsMananger
