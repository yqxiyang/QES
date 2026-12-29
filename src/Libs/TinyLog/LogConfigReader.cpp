#include "LogConfigReader.h"
#include "LogTask.h"
#include "qmath.h"
#include <QDir>
#include <QFile>
#include <QApplication>
#include <QDomDocument>

////////////////////////////////////////
// 定义XML文件中使用的各项节点
const QString sc_tagLog                     = "Log";

const QString sc_tagViewConfig              = "ViewConfig";
const QString sc_tagbackground              = "background";
const QString sc_tagalternateBackground     = "alternateBackground";
const QString sc_tagmaxRowCount             = "maxRowCount";

const QString sc_tagLevelConfig             = "LevelConfig";
const QString sc_tagLevel                   = "Level";
const QString sc_tagname                    = "name";
const QString sc_tagenumValue               = "enumValue";
const QString sc_tagbackgroundColor         = "backgroundColor";
const QString sc_tagtextColor               = "textColor";
const QString sc_tagfontFamily              = "fontFamily";
const QString sc_tagfontSize                = "fontSize";
const QString sc_tagfontStyle               = "fontStyle";
const QString sc_tagtimeout                 = "timeout";

const QString sc_tagFileConfig              = "FileConfig";
const QString sc_tagFile                    = "File";
const QString sc_tagcategory                = "category";
const QString sc_tagfilePath                = "filePath";
const QString sc_tagfileName                = "fileName";
const QString sc_tagmaxFileSize             = "maxFileSize";

////////////////////////////////////////

/*!
   \brief 将原始的文本大小配置数据 \a strSize 转换为以 Byte 为单位的字节数
        移自旧的Log构件
 */
quint64 parseSize(const QString &strSize)
{
    qint64 base = 0;
    qint64 index = 0;

    QString adjSize = strSize.toLower();
    if(adjSize.endsWith(QStringLiteral("kb")))
        index = 10;
    else if(adjSize.endsWith(QStringLiteral("mb")))
        index = 20;
    else if(adjSize.endsWith(QStringLiteral("gb")))
        index = 30;
    else if(adjSize.endsWith(QStringLiteral("tb")))
        index = 40;
    else if(adjSize.endsWith(QStringLiteral("pb")))
        index = 50;
    else if(adjSize.endsWith(QStringLiteral("eb")))
        index = 60;

    if(index != 0)
        adjSize.chop(2);
    base = adjSize.toLongLong();

    return qint64(base * std::pow(2, index));
}

/*!
   \class LogConfigReader
   \inmodule TinyLogModule
   \brief 日志配置解析读取类，用于解析日志XML配置文件并取得相关配置信息。
 */

/*!
   \brief LogConfigReader::LogConfigReader 构造函数
 */
LogConfigReader::LogConfigReader()
{
}

/*!
   \brief 创建默认的配置项，不同于 parse() 函数，此函数不需要传入文件路径，
        通过代码创建默认的配置项
 */
void LogConfigReader::createDefaultConfig()
{
    // 清空缓存的数据
    clear();
    // 创建默认的视图配置
    createDefaultViewConfig();
    // 创建默认的等级配置
    createDefaultLevelConfig();
    // 创建默认的文件配置
    createDefaultFileConfig();
}

/*!
   \brief 打开并解析传入的日志XML配置文件 \a filePath , 若解析失败将返回 false,
        可通过 getLastError() 取得错误信息。
 */
bool LogConfigReader::parse(const QString &filePath)
{
    QString realFilePath;  // 最终要打开的真实文件路径
    QFileInfo inputInfo(filePath);

    // ==============================================
    // 第一步：智能判断输入是 文件 还是 文件夹
    // ==============================================
    if (inputInfo.isFile())
    {
        // 情况1：传入的是一个已存在的文件 → 直接用
        realFilePath = filePath;
    }
    else
    {
        // 情况2：传入的是 文件夹 或 不存在的路径 → 统一按文件夹处理
        QString targetDir = filePath;
        realFilePath = QDir(targetDir).filePath("LogConfig.xml");

        // 检查文件夹是否存在，不存在则创建（包括多层级）
        QDir dir(targetDir);
        if (!dir.exists())
        {
            if (!dir.mkpath(dir.absolutePath()))
            {
                m_strLastError =  QObject::tr("无法创建文件夹：%1").arg(targetDir);
                return false;
            }
        }

        // 检查文件夹内是否已有 LogConfig.xml
        QFile checkFile(realFilePath);
        if (!checkFile.exists())
        {
            // ==============================================
            // 没有配置文件 → 从资源复制一个过去
            // ==============================================
            QFile resFile(":/config/LogConfig.xml");
            if (!resFile.open(QIODevice::ReadOnly | QIODevice::Text))
            {
                m_strLastError =  QObject::tr("读取内置默认配置失败：:/config/LogConfig.xml");
                return false;
            }

            QByteArray xmlData = resFile.readAll();
            resFile.close();

            // 写入到目标路径
            QFile writeFile(realFilePath);
            if (!writeFile.open(QIODevice::WriteOnly | QIODevice::Text))
            {
                m_strLastError =  QObject::tr("写入默认配置失败：%1，错误：%2").arg(realFilePath, writeFile.errorString());
                return false;
            }
            writeFile.write(xmlData);
            writeFile.close();
        }
    }

    // ==============================================
    // 第二步：打开最终确定的配置文件
    // ==============================================
    QFile cfgFile(realFilePath);
    if (!cfgFile.open(QFile::ReadOnly | QFile::Text))
    {
        m_strLastError =  QObject::tr("打开配置文件失败：%1，错误：%2").arg(realFilePath, cfgFile.errorString());
        return false;
    }

    // ==============================================
    // 以下是你原来的代码，完全不动！
    // ==============================================
    QDomDocument doc;
    QString errMessage;
    int     errLine;
    int     errColumn;
    // 解析XML配置
    if (!doc.setContent(&cfgFile, &errMessage, &errLine, &errColumn))
    {
        m_strLastError = QObject::tr("解析日志配置XML文件%1失败，错误：%2，位置%3行%4列")
                .arg(realFilePath).arg(errMessage).arg(errLine).arg(errColumn);
        cfgFile.close();
        return false;
    }
    cfgFile.close();

    // 清空当前缓存的数据
    clear();

    // [Log] 根节点
    QDomElement logEle = doc.documentElement();
    if (sc_tagLog != logEle.tagName())
    {
        m_strLastError = QObject::tr("日志配置文件%1根节点标志非%2").arg(realFilePath).arg(sc_tagLog);
        return false;
    }

    QString errorString;
    if (!parseViewConfig(logEle.firstChildElement(sc_tagViewConfig), &errorString))
    {
        m_strLastError = QObject::tr("日志配置文件%1错误：%2").arg(realFilePath).arg(errorString);
        return false;
    }

    if (!parseLevelConfig(logEle.firstChildElement(sc_tagLevelConfig), &errorString))
    {
        m_strLastError = QObject::tr("日志配置文件%1错误：%2").arg(realFilePath).arg(errorString);
        return false;
    }

    if (!parseFileConfig(logEle.firstChildElement(sc_tagFileConfig), &errorString))
    {
        m_strLastError = QObject::tr("日志配置文件%1错误：%2").arg(realFilePath).arg(errorString);
        return false;
    }

    return true;
}

/*!
   \brief 清空当前解析读取类中缓存的数据
 */
void LogConfigReader::clear()
{
    m_hashLvlToData.clear();
    m_hashCtgyToConf.clear();
}

/*!
   \brief 读取视图配置，若XML节点 \a viewCfgEle 为空，使用默认配置，若解析错误则返回 false，
        错误信息存储在 \a strError

   \code
    <!-- 视图配置[ViewConfig]  默认背景颜色(background) 默认交替背景颜色(alternateBackground) 最大行数(maxRowCount) -->
    <ViewConfig background="#00ffff"	alternateBackground="#ff00ff" maxRowCount="5000"/>
   \endcode
 */
bool LogConfigReader::parseViewConfig(const QDomElement &viewCfgEle, QString *strError)
{
    Q_UNUSED(strError)

    if (viewCfgEle.isNull())
    {
        // 视图配置为空，使用默认配置
        createDefaultViewConfig();
    }
    else
    {
        if (viewCfgEle.hasAttribute(sc_tagmaxRowCount))
        {
            m_nMaxRowCount = viewCfgEle.attribute(sc_tagmaxRowCount).toInt();
            if (m_nMaxRowCount <= 0)
            {
                *strError = QObject::tr("最大行数配置为%1 (%2行%3列)")
                        .arg(m_nMaxRowCount).arg(viewCfgEle.lineNumber()).arg(viewCfgEle.columnNumber());
                return false;
            }
        }
        else
        {
            m_nMaxRowCount = 5000;
        }

        m_backGround = QColor(viewCfgEle.attribute(sc_tagbackground));
        m_alternateBackground = QColor(viewCfgEle.attribute(sc_tagalternateBackground));
    }

    return true;
}

/*!
   \brief 读取日志等级配置，若XML节点 \a lvlCfgEle 为空，使用默认配置，若解析错误则返回 false，
        错误信息存储在 \a strError

   \code
    <!-- 日志等级配置[LevelConfig] -->
    <!-- 日志等级[Level] 等级名称(name) 值(enumValue) 文本背景(backgroundColor) 文本颜色(textColor) 文本字体(Microsoft Yahei) 大小(fontSize) 风格(fontStyle) Tip超时时间(timeout) -->
    <LevelConfig>
        <Level name="调试" 	enumValue="0" 	backgroundColor="" 	textColor="#6C7EC2" 	fontFamily="Microsoft Yahei" 	fontSize="10" fontStyle="normal" timeout="1000" />
        <Level name="Example" 	enumValue="2" 	backgroundColor="" 	textColor="#50BC6C" 	fontFamily="Microsoft Yahei" 	fontSize="10" fontStyle="" timeout="-1" />
    </LevelConfig>
   \endcode
 */
bool LogConfigReader::parseLevelConfig(const QDomElement &lvlCfgEle, QString *strError)
{
    if (lvlCfgEle.isNull())
    {
        // 等级配置为空，使用默认配置
        createDefaultLevelConfig();
    }
    else
    {
        QDomElement lvlEle = lvlCfgEle.firstChildElement(sc_tagLevel);
        while (lvlEle.isElement())
        {
            // 创建新的临时变量
            LogItemData itemData;

            itemData.m_Name = lvlEle.attribute(sc_tagname);
            // 取得日志等级
            itemData.m_nLevel = lvlEle.attribute(sc_tagenumValue).toInt();
            if (m_hashLvlToData.contains(itemData.m_nLevel))
            {
                if (nullptr != strError)
                {
                    *strError = QObject::tr("存在相同的日志等级值 %1(名称%2) (%3行%4列)")
                            .arg(itemData.m_nLevel).arg(itemData.m_Name).arg(lvlEle.lineNumber()).arg(lvlEle.columnNumber());
                }
                return false;
            }

            // 若无配置，则Color设置为invalid，使用默认配置
            itemData.m_Background = QColor(lvlEle.attribute(sc_tagbackgroundColor));
            itemData.m_TextColor = QColor(lvlEle.attribute(sc_tagtextColor));

            // 设置等级文本字体
            if (lvlEle.hasAttribute(sc_tagfontFamily))
            {
                itemData.m_TextFont.setFamily(lvlEle.attribute(sc_tagfontFamily));
            }
            if (lvlEle.hasAttribute(sc_tagfontSize))
            {
                itemData.m_TextFont.setPixelSize(lvlEle.attribute(sc_tagfontSize).toInt());
            }
            if (lvlEle.hasAttribute(sc_tagfontStyle))
            {
                itemData.m_TextFont.setStyleName(lvlEle.attribute(sc_tagfontStyle));
            }

            // 记录提示框超时时间
            if (lvlEle.hasAttribute(sc_tagtimeout))
            {
                itemData.m_nTimeout = lvlEle.attribute(sc_tagtimeout).toInt();
            }

            // 记录日志等级信息
            m_hashLvlToData.insert(itemData.m_nLevel, itemData);
            // 继续下一节点
            lvlEle = lvlEle.nextSiblingElement(sc_tagLevel);
        }
    }

    return true;
}

/*!
   \brief 读取文件配置，若XML节点 \a fileCfgEle 为空，使用默认配置，若解析错误则返回 false，
        错误信息存储在 \a strError

   \code
    <!-- 文件配置[FileConfig] -->
    <!-- 文件[File] 分类名(category) 文件路径(filePath) 文件名称(fileName) 文件分片大小(maxFileSize) -->
    <FileConfig>
        <File category="Default" 	filePath="/Log/%{date}" 	fileName="%{date}_%{category}.log" 	maxFileSize="100MB" />
        <File category="Network" 	filePath="/Log/%{date}" 	fileName="%{date}_%{category}.dat" 	maxFileSize="100MB" />
    </FileConfig>
   \endcode
 */
bool LogConfigReader::parseFileConfig(const QDomElement &fileCfgEle, QString *strError)
{
    if (fileCfgEle.isNull())
    {
        // 文件配置为空，使用默认配置
        createDefaultFileConfig();
    }
    else
    {
        QDomElement fileEle = fileCfgEle.firstChildElement(sc_tagFile);
        while (fileEle.isElement())
        {
            TL::LogConf logConf;

            logConf.m_strCategory = fileEle.attribute(sc_tagcategory);
            if (logConf.m_strCategory.isEmpty()
                    || m_hashCtgyToConf.contains(logConf.m_strCategory))
            {
                if (nullptr != strError)
                {
                    *strError = QObject::tr("日志文件配置分类名为空或存在重复的分类名:%1。(%2行%3列)")
                            .arg(logConf.m_strCategory).arg(fileEle.lineNumber()).arg(fileEle.columnNumber());
                }
                return false;
            }

            if (!fileEle.hasAttribute(sc_tagfilePath))
            {
                if (nullptr != strError)
                {
                    *strError = QObject::tr("日志文件(分类名：%1)路径未配置。(%2行%3列)")
                            .arg(logConf.m_strCategory).arg(fileEle.lineNumber()).arg(fileEle.columnNumber());
                }
                return false;
            }
            logConf.m_strDirPath = fileEle.attribute(sc_tagfilePath);

            if (!fileEle.hasAttribute(sc_tagfileName))
            {
                if (nullptr != strError)
                {
                    *strError = QObject::tr("日志文件(分类名: %1)名称未配置。(%2行%3列)")
                            .arg(logConf.m_strCategory).arg(fileEle.lineNumber()).arg(fileEle.columnNumber());
                }
                return false;
            }
            logConf.m_strFileName = fileEle.attribute(sc_tagfileName);

            // 解析文件大小
            if (fileEle.hasAttribute(sc_tagmaxFileSize))
            {
                logConf.m_nMaxFileSize = parseSize(fileEle.attribute(sc_tagmaxFileSize));
                if (0 == logConf.m_nMaxFileSize)
                {
                    if (nullptr != strError)
                    {
                        *strError = QObject::tr("日志文件(分类名: %1)分片大小配置异常。(%2行%3列)")
                                .arg(logConf.m_strCategory).arg(fileEle.lineNumber()).arg(fileEle.columnNumber());
                    }
                    return false;
                }
            }

            // 记录日志等级信息
            m_hashCtgyToConf.insert(logConf.m_strCategory, logConf);
            // 继续下一节点
            fileEle = fileEle.nextSiblingElement(sc_tagFile);
        }
    }

    return true;
}

/*!
   \brief 创建默认的视图配置
 */
void LogConfigReader::createDefaultViewConfig(void)
{
    m_nMaxRowCount = 5000;
    m_backGround = QColor(0xFFFFFF);
    m_alternateBackground = QColor(Qt::lightGray);
}

/*!
   \brief 创建默认的等级配置
 */
void LogConfigReader::createDefaultLevelConfig(void)
{
    m_hashLvlToData[TL::Debug]       = LogItemData(TL::Debug,       QObject::tr("调试"), 0xFFFFFF, 0x6C7EC2, QFont());
    m_hashLvlToData[TL::Information] = LogItemData(TL::Information, QObject::tr("信息"), 0xFFFFFF, 0x50BC6C, QFont());
    m_hashLvlToData[TL::Warning]     = LogItemData(TL::Warning,     QObject::tr("警告"), 0xFFFFFF, 0xDE9E24, QFont());
    m_hashLvlToData[TL::Critical]    = LogItemData(TL::Critical,    QObject::tr("严重"), 0xFFFFFF, 0xD73333, QFont());
}

/*!
   \brief 创建默认的文件配置
 */
void LogConfigReader::createDefaultFileConfig(void)
{
    m_hashCtgyToConf.insert(TL::DefaultCategory, getDefaultConf());
    m_hashCtgyToConf.insert(TL::NetworkCategory, getNetworkConf());
}
