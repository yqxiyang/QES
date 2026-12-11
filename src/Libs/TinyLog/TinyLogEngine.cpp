#include "TinyLogEngine.h"

#include <QDir>
#include <QFile>
#include <QApplication>
#include <QDomElement>

#include "LogWidget.h"

// 内部的分类标识
const char *sc_InternalCategory = "InternalCategory";
// 日志引擎全局静态实例
Q_GLOBAL_STATIC(TinyLogEngine, TLInstance)

/*!
  \class TinyLogEngine
  \inmodule TinyLogModule
  \brief TinyLog 引擎，使用 Qt 的事件循环将各线程的日志转发至日志处理线程
 */

/*!
   \brief 构造函数
 */
TinyLogEngine::TinyLogEngine()
    : m_pTipsManager(new LogTipsMananger)
{
    qRegisterMetaType<TL::LogConf>("TL::LogConf");
    qRegisterMetaType<LogItemData>("LogItemData");
    qRegisterMetaType<QHash<int, LogItemData> >("QHash<int, LogItemData>");
    qRegisterMetaType<QHash<QString, TL::LogConf> >("QHash<QString, TL::LogConf>");
    qRegisterMetaType<QHash<int, QString> >("QHash<int, QString>");

    setObjectName("TinyLogEngine");
    if (qApp && this->thread() != qApp->thread())
    {
        fprintf(stderr, "TinyLogEngine not create in main thread!");
        moveToThread(qApp->thread());
    }

    // 创建任务分发类
    m_pTaskDispatcher = new LogTaskDispatcher;
    m_pTaskDispatcher->setObjectName("TinyLogEngine::m_pTaskDispatcher");
    QObject::connect(this, SIGNAL(sigInitLogTask(QHash<QString,TL::LogConf>,QHash<int,QString>)),
                     m_pTaskDispatcher, SLOT(onInitLogTask(QHash<QString,TL::LogConf>,QHash<int,QString>)));
    moveProcessorToThread(m_pTaskDispatcher);

    // 配置提示框管理服务
    QObject::connect(this, SIGNAL(sigInitLogItemData(QHash<int,LogItemData>)),
                     m_pTipsManager.data(), SLOT(onInitLogItemData(QHash<int,LogItemData>)));

    m_WorkThread.setObjectName("TinyLogEngine::m_WorkThread");
    m_WorkThread.start();

    // 初始化配置(使用默认配置)
    m_ConfigReader.createDefaultConfig();
    initByReader(m_ConfigReader);

    //! \note 程序退出时停止工作线程，必须连接
    // 静态变量在析构时主循环已退出，此时通过信号抛出的析构信息无法处理，
    // 需要在主循环退出前清理
    QObject::connect(qApp, &QApplication::aboutToQuit, this, [this](){
        // 停止工作线程(释放各日志记录类)
        m_WorkThread.quit();
        m_WorkThread.wait();

        // 关闭提示框
        m_pTipsManager->onQuit();

        m_hashLogWid.clear();
    });
}

/*!
   \brief 析构函数
 */
TinyLogEngine::~TinyLogEngine()
{
}

/*!
   \brief 取得日志引擎实例
 */
TinyLogEngine *TinyLogEngine::instance()
{
    return TLInstance();
}

/*!
   \brief 取得日志引擎的启动时间
 */
QString TinyLogEngine::getStartDateTime()
{
    static const QString dateTime = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    return dateTime;
}

/*!
   \brief 将事件处理服务 \c processor 移动至单独的工作线程
 */
void TinyLogEngine::moveProcessorToThread(QObject *processor)
{
    if (nullptr != processor)
    {
        processor->setParent(nullptr);
        processor->moveToThread(&m_WorkThread);
        QObject::connect(&m_WorkThread, &QThread::finished,
                         processor, &LogTask::deleteLater);
    }
}

/*!
   \brief 追加文本日志，将通过 Qt 的事件循环将 TextLogEvent 分发至 LogTask 和 LogWidget 。

    传入信息包括日志等级 \a lvl , 日志信息 \a info , 以及日志分类 \a strCategory
 */
void TinyLogEngine::appendText(int lvl, const QString &info, const QString &strCategory)
{
    QCoreApplication::postEvent(m_pTaskDispatcher, new TextLogEvent(lvl, info, strCategory));

    // 转发至界面
    m_WidMutex.lock();
    QHash<QString, LogWidget*>::iterator findItr = m_hashLogWid.find(strCategory);
    while (findItr != m_hashLogWid.end()
            && strCategory == findItr.value()->getCategory())
    {
        QCoreApplication::postEvent(findItr.value(), new TextLogEvent(lvl, info, strCategory));
        ++findItr;
    }
    m_WidMutex.unlock();
}

/*!
   \brief 追加网络日志，通过 Qt 的事件循环将 NetLogEvent 分发至 LogTask 。

    传入信息包括日志数据 \a array , 日志信息 \a info , 以及日志分类 \a strCategory
 */
void TinyLogEngine::appendNet(const QByteArray &array, const QString info, const QString &strCategory)
{
    QCoreApplication::postEvent(m_pTaskDispatcher, new NetLogEvent(array, info, strCategory));
}

/*!
   \brief 追加提示日志，通过 Qt 的事件循环将 TipLogEvent 分发至 LogTipsMananger 。

    传入信息包括日志等级 \a lvl , 日志信息 \a info
 */
void TinyLogEngine::appendTip(int lvl, const QString &info)
{
    QCoreApplication::postEvent(m_pTipsManager.data(), new TipLogEvent(lvl, info));
}

/*!
   \brief 创建日志窗口，自动接收记录的文本日志并更新至界面。通过 \a category 区分展示的日志类型。

   \note 必须在GUI线程中使用，若创建的日志窗口未设置父类 \a parent ，需外部进行析构处理。
 */
QWidget *TinyLogEngine::createLogWidget(QWidget *parent, const QString &category)
{
    LogWidget *pWid = new (std::nothrow) LogWidget(parent);
    pWid->setCategory(category);
    pWid->setProperty(sc_InternalCategory, category);
    pWid->setObjectName(QString("LogWidget[%1]").arg(category));

    // 设置相关属性
    pWid->setMaxRowCount(m_ConfigReader.getViewMaxRowCount());
    pWid->setBaseColor(m_ConfigReader.getViewBackground());
    pWid->setAlternateBaseColor(m_ConfigReader.getViewAlternateBackground());

    // 设置日志配置数据
    pWid->onInitLogItemData(m_hashLvlToData);
    QObject::connect(this, SIGNAL(sigInitLogItemData(QHash<int,LogItemData>)),
                     pWid, SLOT(onInitLogItemData(QHash<int,LogItemData>)));
    // 绑定界面析构后清理记录
    QObject::connect(pWid, SIGNAL(destroyed(QObject*)),
                     this, SLOT(onLogWidDestroyed(QObject*)));

    // 追加记录
    m_WidMutex.lock();
    m_hashLogWid.insert(category, pWid);
    m_WidMutex.unlock();

    return pWid;
}

/*!
   \brief 根据日志配置文件 \a configPath 初始化日志，
        包括日志等级和文本的映射，日志展示的条目颜色。
        若解析错误，将返回 false , 同时 \a strError 会包含错误信息
 */
bool TinyLogEngine::initLogConf(const QString &configPath, QString *strError)
{
    // 解析文件
    if (!m_ConfigReader.parse(configPath))
    {
        if (nullptr != strError)
        {
            // 取得最后的错误信息
            *strError = m_ConfigReader.getLastError();
        }
        return false;
    }

    // 根据此读取类更新配置
    initByReader(m_ConfigReader);
    return true;
}

/*!
   \brief 根据传入的 \a reader 配置读取信息重置当前所有日志配置，
        包括日志保存管理，日志展示界面，日志弹窗管理服务
 */
void TinyLogEngine::initByReader(const LogConfigReader &reader)
{
    // 取得视图配置
    int nMaxRowCount = reader.getViewMaxRowCount();
    QColor bkgColor = reader.getViewBackground();
    QColor altBkgColor = reader.getViewAlternateBackground();
    // 根据日志等级配置取得名称映射
    QHash<int, QString> hashLvlName;

    // 配置加锁
    QMutexLocker _locker(&m_ConfMutex);

    // 取得日志配置
    m_hashCategoryToConf = reader.getLogConf();
    // 取得日志等级区分配置
    m_hashLvlToData = reader.getItemData();

    for (QHash<int, LogItemData>::iterator itr = m_hashLvlToData.begin(); itr != m_hashLvlToData.end(); ++itr)
    {
        hashLvlName.insert(itr.key(), itr.value().m_Name);
    }

    // 更新存储文件数据
    Q_EMIT sigInitLogTask(m_hashCategoryToConf, hashLvlName);

    // 更新界面
    m_WidMutex.lock();
    QHash<QString, LogWidget*>::iterator itr = m_hashLogWid.begin();
    for (; itr != m_hashLogWid.end(); ++itr)
    {
        // 更新界面数据
        itr.value()->setMaxRowCount(nMaxRowCount);
        itr.value()->setBaseColor(bkgColor);
        itr.value()->setAlternateBaseColor(altBkgColor);
    }
    m_WidMutex.unlock();

    // 更新日志窗口和弹窗提示管理
    Q_EMIT sigInitLogItemData(m_hashLvlToData);
}

/*!
   \brief 获取日志分类名为 \a category 的配置信息
 */
TL::LogConf TinyLogEngine::getLogConf(const QString &category)
{
    TL::LogConf conf;
    m_ConfMutex.lock();
    conf = m_hashCategoryToConf.value(category);
    m_ConfMutex.unlock();

    return conf;
}

/*!
   \brief 设置分类名为 \a category 的日志配置为 \a conf ，若日志配置已存在，将更新日志配置
        \a internal 用于内部标识，防止循环传入配置
 */
void TinyLogEngine::setLogConf(const QString &category, const TL::LogConf &conf, bool internal)
{
    m_ConfMutex.lock();
    m_hashCategoryToConf.insert(category, conf);
    m_ConfMutex.unlock();

    // 非内部创建的配置，将添加至任务处理
    if (!internal)
    {
        // 在分发类中创建配置
        QMetaObject::invokeMethod(m_pTaskDispatcher, "addLogTask", Qt::QueuedConnection,
                                  Q_ARG(QString, category),
                                  Q_ARG(TL::LogConf, conf));
    }
}

/*!
   \brief 当记录的日志展示控件 \a wid 被销毁时，移出记录，不再向其转发日志事件
 */
void TinyLogEngine::onLogWidDestroyed(QObject *pWid)
{
    if (nullptr != pWid)
    {
        //! \warning 通过 destroyed 抛出的信号在槽函数中无法通过 qobject_cast 或 dynamic_cast 转换？

        QString strCategory = pWid->property(sc_InternalCategory).toString();
        if (!strCategory.isEmpty())
        {
            m_WidMutex.lock();
            m_hashLogWid.remove(strCategory, reinterpret_cast<LogWidget *>(pWid));
            m_WidMutex.unlock();
        }
    }
}
