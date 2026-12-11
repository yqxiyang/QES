#include "TinyLog.h"
#include "TinyLogEngine.h"

#include "LogHistory/LogHistoryWidget.h"

//#define PRINT_DEBUG
#ifdef PRINT_DEBUG
#include <QDebug>
#endif

/*!
   \page TinyLog-Index.html
   \title TinyLog Library

   \brief TinyLog动态库提供简单的日志记录及展示功能

   \section1 How to use
    提供的日志接口可见 \l{TL}{日志库接口} .

    记录文本日志时，在 TL::logText() 函数中填入文本信息及日志等级，日志将记录至文件，
    若存在日志展示控件，将在界面更新，默认的日志等级为 TL::Information 。
    \code
        TL::logText(tr("日志信息"), TL::Information);
    \endcode

    记录网络日志时，在 TL::logNetwork() 函数中填入十六进制数据，日志将记录至文件。
    \code
        QByteArray data;
        TL::logNetwork(data, tr("接收命令"));
    \endcode

    提供日志展示的窗口，通过 TL::createLogWidget() 获取实例后手动布局
    \code
        QWidget *pLogWidget = TL::createLogWidget(this);
        ui->pLogLaout->addWidget(pLogWidget);
    \endcode
    \note 若未指定父窗口，需要手动析构日志窗口
    \code
        ::~Destruct()
        {
            pLogWidget->deleteLater();
        }
    \endcode

   \section1 Reference
        \list \l{TinyLog C++ Classes}{所有的C++类}
            \list
            \li \l{TL}{日志库接口}
            \li \l{TinyLog Module}{TinyLog模块}
            \li \l{Log Event C++ Classes}{日志事件}
            \endlist
        \endlist
 */

/*!
   \module TinyLogModule
   \title TinyLog Module
   \ingroup modules

   \brief TinyLog 模块

        提供简单的日志记录及展示功能, 可记录日志至文件, 提供界面展示文本日志,
        弹窗提示重要日志信息等。
 */

/*!
   \page TinyLog-Classes.html
   \title TinyLog C++ Classes
   \ingroup classlists

   \brief TinyLog日志库中的所有C++类

   \generatelist classes
 */

/*!
   \group LogEventList
   \title Log Event C++ Classes

    TinyLog 日志库中的所有日志事件，每个日志事件用于不同的日志。

   \generatelist LogEventList
 */

/*!
   \namespace TL
   \inmodule TinyLogModule

   \brief \b TL 是 \b TinyLog 的缩写，此命名空间下的函数为
         \l {TinyLog Module}{日志模块} 的外部接口
 */

/*!
   \enum TL::Level
        日志等级，不同等级提供不同的文本

   \value Debug
        调试日志
   \value Information
        信息日志，默认的日志等级
   \value Warning
        警告日志
   \value Critical
        严重日志

   \omitvalue LevelCount
  */

const QString TL::DefaultCategory = "Default";
const QString TL::NetworkCategory = "Network";

/*!
   \brief 根据日志等级 \a lvl 和日志信息 \a info 记录文本日志数据，
        文本日志将自动保存至文件中，若已存在创建的日志展示控件，将自动在界面更新显示。

        使用文本日志实例:
   \code
        TL::logText(tr("日志信息"), TL::Information);
   \endcode

   \note 此函数线程安全

   \sa TextLogEvent
 */
void TL::logText(const QString &info, int lvl, const QString &category)
{
#ifdef PRINT_DEBUG
    qDebug() << category << lvl << info;
#endif

    TinyLogEngine::instance()->appendText(lvl, info, category);
}

/*!
   \brief 根据日志数据 \a data 和 日志信息 \a info 记录网络日志数据，
        网络日志将自动保存至文件中。十六进制数据 \a data 将自动转换为文本数据，
        例如 \b { 0x0F010002... } 转换为 \b { 0F 01 00 02 ... }

        使用网络日志示例:
   \code
        QByteArray data;
        TL::logNetwork(data, tr("接收命令"));
   \endcode

   \note 此函数线程安全

   \sa NetLogEvent
 */
void TL::logNetwork(const QByteArray &data, const QString info, const QString &category)
{
#ifdef PRINT_DEBUG
    qDebug() << category << info << data.toHex();
#endif

    TinyLogEngine::instance()->appendNet(data, info, category);
}

/*!
   \brief 根据日志等级 \a lvl 和日志信息 \a info 展示弹出提示框

        使用提示框日志示例:
   \code
        TL::logTip("处理完成", TL::Information)
   \endcode

   \note 此函数线程安全

   \sa TipLogEvent
 */
void TL::logTip(const QString &info, int lvl)
{
    TinyLogEngine::instance()->appendTip(lvl, info);
}

/*!
   \brief 创建日志窗口，自动接收记录的文本日志并更新至界面。

        提供日志展示的窗口，获取实例后手动布局
    \code
        QWidget *pLogWidget = TL::createLogWidget(this);
        ui->pLogLaout->addWidget(pLogWidget);
    \endcode
    \note 若未指定父窗口，需要手动析构日志窗口
    \code
        ::~Destruct()
        {
            pLogWidget->deleteLater();
        }
    \endcode

   \note 若创建的日志窗口未设置父类 \a parent，需外部进行析构处理。
   \warning 此函数线程不安全，由于 QWidget 限制，不允许在非GUI线程调用。
 */
QWidget *TL::createLogWidget(QWidget *parent, const QString &category)
{
    return TinyLogEngine::instance()->createLogWidget(parent, category);
}

/*!
   \brief 创建日志历史记录窗口，将展示目录 \a logPath 下的文件，需要指定父窗口，
        否则无法自动解析。

   \code
        QString logPath = qApp->applicationDirPath() + QDir::separator() + QString("Log");
        QWidget *pLogHistoryWidget = TL::createLogHistoryWidget(logPath, this);
        ui->pLogLaout->addWidget(pLogHistoryWidget);
   \endcode
 */
QWidget *TL::createLogHistoryWidget(const QString &logPath, QWidget *parent)
{
    return new (std::nothrow) LogHistoryWidget(logPath, parent);
}

/*!
   \brief 根据日志配置文件 \a configPath 初始化日志，包括日志等级和文本的映射，
        日志展示的条目颜色等。若初始化失败将返回 false , 且错误信息包含在 strError 中。
 */
bool TL::initLogConf(const QString &configPath, QString *strError)
{
    return TinyLogEngine::instance()->initLogConf(configPath, strError);
}

/*!
   \brief 获取日志分类名为 \a category 的配置信息
 */
TL::LogConf TL::getLogConf(const QString &category)
{
    return TinyLogEngine::instance()->getLogConf(category);
}

/*!
   \brief 设置分类名为 \a category 的日志配置为 \a conf ，若日志配置已存在，将更新日志配置
 */
void TL::setLogConf(const QString &category, const LogConf &conf)
{
    TinyLogEngine::instance()->setLogConf(category, conf);
}

/*!
   \class LogConf
   \brief 用于配置日志文件的结构体
        包含日志分类，日志文件路径，日志名称及日志最大文件大小

    \table
        \header \li 匹配串      \li 用途
        \row    \li %{app}      \li 匹配程序执行路径，可用于文件路径
        \row    \li %{date}     \li 匹配日期，可用于文件路径和文件名称
        \row    \li %{category} \li 匹配文件分类名，可用于文件名称
    \endtable
 */

/*!
   \brief 默认构造函数
 */
TL::LogConf::LogConf()
    : m_nMaxFileSize(1024 * 1024 * 100)
{
    // 默认100MB
}

/*!
   \brief 根据传入的日志分类名 \a ctgy 、日志文件路径 \a dir 、日志文件名称 \a name
        及文件分片大小 \a size 构造结构体
 */
TL::LogConf::LogConf(const QString &ctgy, const QString &dir, const QString &name, int size)
    : m_strCategory(ctgy)
    , m_strDirPath(dir)
    , m_strFileName(name)
    , m_nMaxFileSize(size)
{
}

/*!
   \brief 拷贝 \a other 的数据构造结构体
 */
TL::LogConf::LogConf(const LogConf &other)
    : m_strCategory(other.m_strCategory)
    , m_strDirPath(other.m_strDirPath)
    , m_strFileName(other.m_strFileName)
    , m_nMaxFileSize(other.m_nMaxFileSize)
{
}
