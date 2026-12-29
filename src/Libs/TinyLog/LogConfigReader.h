/*******************************************************************************
@Author(renb)
@Project(TinyLog)
@Date(2021-07-05)
@Module(TinyLog)
@File(LogConfigReader.h)
@Version(V1.0)
@Desc: 日志配置读取类
--------------------------------------------------------------------------------
@ModifyHistory:
Date        Ver     Author      Desc
********************************************************************************/

#ifndef LOGCONFIGREADER_H
#define LOGCONFIGREADER_H

#include <QString>
#include <QList>
#include <QHash>
#include <QFont>
#include <QDomElement>

#include "TinyLog.h"
#include "LogDefine.h"

/*******************************************************************************
@Name: LogConfigReader 日志配置读取类
@Author(renb)
@Date(2021-07-05)
@Desc: 读取日志配置文件，获取配置内容
@Association class:
*******************************************************************************/
class LogConfigReader
{
public:
    LogConfigReader(void);

    // 创建默认的配置
    void createDefaultConfig(void);

    // 解析文件并取得是否解析成功
    bool parse(const QString &filePath);

    // 取得视图的最大行数
    inline int getViewMaxRowCount() const { return m_nMaxRowCount; }
    // 取得视图的背景颜色和交替背景颜色配置
    inline QColor getViewBackground() const { return m_backGround; }
    inline QColor getViewAlternateBackground() const { return m_alternateBackground; }

    // 取得日志层级对应的数据
    inline QHash<int, LogItemData> getItemData(void) const { return m_hashLvlToData; }
    // 取得日志分类对应的日志配置
    inline QHash<QString, TL::LogConf> getLogConf(void) const { return m_hashCtgyToConf; }
    // 取得最后的错误信息
    inline QString getLastError(void) const { return m_strLastError; }

    // 清空当前配置
    void clear(void);

protected:
    // 解析视图配置节点
    bool parseViewConfig(const QDomElement &viewCfgEle, QString *strError = nullptr);
    // 解析等级配置节点
    bool parseLevelConfig(const QDomElement &lvlCfgEle, QString *strError = nullptr);
    // 解析文件配置节点
    bool parseFileConfig(const QDomElement &fileCfgEle, QString *strError = nullptr);

    // 创建默认的视图配置
    void createDefaultViewConfig(void);
    // 创建默认的等级配置
    void createDefaultLevelConfig(void);
    // 创建默认的文件配置
    void createDefaultFileConfig(void);

private:
    QString                     m_strLastError;         // 最后的错误信息

    int                         m_nMaxRowCount;         // 日志视图最大的行数
    QColor                      m_backGround;           // 日志视图默认的背景颜色
    QColor                      m_alternateBackground;  // 日志视图默认的交替背景颜色
    QHash<int, LogItemData>     m_hashLvlToData;        // 日志显示配置
    QHash<QString, TL::LogConf> m_hashCtgyToConf;       // 日志文件配置

    Q_DISABLE_COPY(LogConfigReader)
};

#endif // LOGCONFIGREADER_H
