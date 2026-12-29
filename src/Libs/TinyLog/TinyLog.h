/*******************************************************************************
@Author(renb)
@Project(TinyLog)
@Date(2021-04-01)
@Module(TinyLog)
@File(TinyLog.h)
@Version(V1.0)
@Desc: 用于提供日志记录和展示的简单日志库，日志记录多线程安全

@Example: 使用日志接口示例
    1. 记录文本日志
        TL::logText(tr("文本日志"), TL::Information);
    2. 记录网络日志
        QByteArray data;
        TL::logNetwork(data, tr("数据错误应答"));
    3. 显示日志提示
        TL::logTip(tr("处理完成"));
    4. 创建日志窗口，需要手动释放窗口
        QWidget *pLogWid = TL::createLogWidget(parent);
        otherWindow->addWidget(pLogWid);
        // 必须手动释放或指定父窗口
        * pLogWid->setParent(this);
        * pLogWid->deleteLater();

@Config: 日志配置示例
    <!-- TL日志配置文件 Version1.0 Date(2021/07/12) -->
    <!-- 字段标志*的为当前节点的必须配置项，其它为可选项，当前所有配置均可缺省 -->
    <Log>
        <!-- 视图配置[ViewConfig]  默认背景颜色(background) 默认交替背景颜色(alternateBackground) 最大行数(maxRowCount) -->
        <ViewConfig background="#FFFFFF"	alternateBackground="lightGray"  maxRowCount="5000"/>

        <!-- 日志层级配置[LevelConfig] -->
        <!-- 日志层级[Level] *层级名称(name) *值(enumValue) 文本背景(backgroundColor) 文本颜色(textColor) 文本字体(Microsoft Yahei) 大小(fontSize) 风格(fontStyle) Tip超时时间(timeout) -->
        <LevelConfig>
            <Level name="调试" 	enumValue="0" 	backgroundColor="" 	textColor="#6C7EC2" 	fontFamily="Microsoft Yahei" 	fontSize="10" 	fontStyle="normal" 	timeout="1000"	/>
            <Level name="信息" 	enumValue="1" 	backgroundColor="" 	textColor="#50BC6C" 	fontFamily="Microsoft Yahei" 	fontSize="10" 	fontStyle="normal" 	timeout="1000"	/>
            <Level name="警告" 	enumValue="2" 	backgroundColor="" 	textColor="#DE9E24" 	fontFamily="Microsoft Yahei" 	fontSize="10" 	fontStyle="normal" 	timeout="3000"	/>
            <Level name="严重" 	enumValue="3" 	backgroundColor="" 	textColor="#D73333" 	fontFamily="Microsoft Yahei" 	fontSize="10" 	fontStyle="blod"    timeout="-1" 	/>
            <Level name="其它" 	enumValue="4" 	backgroundColor="" 	textColor="#591111" 	fontFamily="Microsoft Yahei" 	fontSize="10" 	fontStyle="normal" 	/>
        </LevelConfig>

        <!-- 文件配置[FileConfig] -->
        <!-- 文件[File] *分类名(category) *文件路径(filePath) *文件名称(fileName) 文件分片大小(maxFileSize) -->
        <FileConfig>
            <File category="Default" 	filePath="%{app}/Log/%{date}" 	fileName="%{date}_%{category}.log" 	maxFileSize="100MB" />
            <File category="Network" 	filePath="%{app}/Log/%{date}" 	fileName="%{date}_%{category}.dat" 	maxFileSize="100MB" />
        </FileConfig>
    </Log>
--------------------------------------------------------------------------------
@ModifyHistory:
Date        Ver     Author      Desc
********************************************************************************/

#ifndef TINYLOG_H
#define TINYLOG_H

#include <QtCore/qglobal.h>
#include <QString>
#include <QByteArray>

class QWidget;

#if defined(TINYLOG_LIBRARY)
#  define TL_EXPORT Q_DECL_EXPORT
#else
#  define TL_EXPORT Q_DECL_IMPORT
#endif

// TinyLog
namespace TL
{
    TL_EXPORT extern const QString DefaultCategory;
    TL_EXPORT extern const QString NetworkCategory;

    // 日志等级(默认配置)
    enum Level
    {
        Debug,          // 调试
        Information,    // 信息
        Warning,        // 警告
        Critical,       // 严重

        LevelCount,
    };

    // 日志文件配置
    struct LogConf
    {
        QString m_strCategory;      // 日志分类名
        QString m_strDirPath;       // 日志文件目录(绝对路径，从根目录开始)
        QString m_strFileName;      // 日志文件名称
        int     m_nMaxFileSize;     // 日志文件最大大小(分包) 单位: byte 默认: 100MB

        TL_EXPORT LogConf();
        TL_EXPORT LogConf(const QString &ctgy, const QString &dir, const QString &name, int size);
        TL_EXPORT LogConf(const LogConf &other);
    };

    /***************************************************************************
    @Name: logText
    @Desc: 记录文本日志
    @Para:
      *info: 日志信息
      *lvl:  日志等级，可根据 initLogConf() 配置或默认配置
      *category: 日志分类，分流日志至对应分类处理
    @Return: void
    ***************************************************************************/
    TL_EXPORT void logText(const QString &info, int lvl = Information, const QString &category = TL::DefaultCategory);

    /***************************************************************************
    @Name: logNetwork
    @Desc: 记录网络数据日志
    @Para:
      *data: 日志数据，自动将HEX数据转换为文本数据
      *info: 日志信息(可选)，用于记录数据信息
      *category: 日志分类，分流日志至对应分类处理
    @Return: void
    ***************************************************************************/
    TL_EXPORT void logNetwork(const QByteArray &data, const QString info = QString(), const QString &category = TL::NetworkCategory);

    /***************************************************************************
    @Name: logTip
    @Desc: 弹出提示框
    @Para:
      *info: 日志信息，展示的提示框数据
      *lvl:  日志等级，可根据 initLogConf() 配置或默认配置
    @Return: void
    ***************************************************************************/
    TL_EXPORT void logTip(const QString &info, int lvl = Information);

    /***************************************************************************
    @Name: createLogWidget
    @Desc: 创建日志窗口
    @Para:
      *parent: 日志窗口的父类指针，若设置为 nullptr ，需要手动析构
      *category: 日志分类，日志窗口仅会展示此分类的日志信息
    @Return:
      *QWidget*: 创建的日志窗口指针
    ***************************************************************************/
    TL_EXPORT QWidget* createLogWidget(QWidget *parent, const QString &category = TL::NetworkCategory);

    /***************************************************************************
    @Name: createLogHistoryWidget
    @Desc: 创建日志管理窗口
    @Para:
      *logPath: 日志根目录
      *parent: 日志管理窗口的父类指针，若设置为 nullptr ，需要手动析构
    @Return:
      *QWidget*: 创建的日志管理窗口指针
    ***************************************************************************/
    TL_EXPORT QWidget* createLogHistoryWidget(const QString &logPath, QWidget *parent);

    /***************************************************************************
    @Name: initLogConf
    @Desc: 初始化日志配置
    @Para:
      *configPata: 配置文件路径
      *strError: 错误原因，若初始化失败，将包含错误信息
    @Return:
      *bool: 是否初始化成功
    ***************************************************************************/
    TL_EXPORT bool initLogConf(const QString &configPath, QString *strError = nullptr);

    /***************************************************************************
    @Name: getLogConf
    @Desc: 取得分类名对应的日志文件配置
    @Para:
      *category: 日志分类名
    @Return:
      *LogConf: 日志文件配置
    ***************************************************************************/
    TL_EXPORT LogConf getLogConf(const QString &category);

    /***************************************************************************
    @Name: setLogConf
    @Desc: 设置分类名对应的日志文件配置
    @Para:
      *category: 日志分类名
      *conf: 日志文件配置
    @Return: void
    ***************************************************************************/
    TL_EXPORT void setLogConf(const QString &category, const LogConf &conf);

}   // namespace TL

#endif // TINYLOG_H
