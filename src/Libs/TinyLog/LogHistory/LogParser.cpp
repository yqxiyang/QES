#include "LogParser.h"

#include <QRegExp>

LogParser::LogParser(void)
    : m_cUnitSeparator('\x1f')
{
#if 0
    m_hashPattern[LogImpl::PatternCategory] = QObject::tr("日志分类");
    m_hashPattern[LogImpl::PatternDateTime] = QObject::tr("时间");
    m_hashPattern[LogImpl::PatternType]     = QObject::tr("类型");
    m_hashPattern[LogImpl::PatternLevel]    = QObject::tr("级别");
    m_hashPattern[LogImpl::PatternPID]      = QObject::tr("进程");
    m_hashPattern[LogImpl::PatternThreadId] = QObject::tr("线程号");
    m_hashPattern[LogImpl::PatternThreadPtr] = QObject::tr("线程指针");
    m_hashPattern[LogImpl::PatternFile]     = QObject::tr("文件");
    m_hashPattern[LogImpl::PatternLine]     = QObject::tr("行号");
    m_hashPattern[LogImpl::PatternFunction] = QObject::tr("函数");
    m_hashPattern[LogImpl::PatternMessage]  = QObject::tr("信息");
#endif

    m_hashPattern["%{date}"] = QObject::tr("日期");
    m_hashPattern["%{level}"] = QObject::tr("等级");
    m_hashPattern["%{info}"] = QObject::tr("信息");
    m_hashPattern["%{data}"] = QObject::tr("数据");
}

LogParser::~LogParser(void)
{
}

/*!
   \brief 设置匹配字串，将会根据Log插件的匹配文本进行解析替换，
        取得匹配子串及文本信息，根据当前的解析符文进行处理
   \example 解析匹配字串
        pattern             = "[%{category} %{datetime}]: %{message}"
        parsePattern        = "[0x1f 0x1f]: 0x1f"
        childPatternText    = "日志分类" "时间" "信息"
 */
void LogParser::setPattern(const QString &pattern)
{
    // 将Log的匹配字串转转换，类似LogImpl::parsePattern()
    m_strParsePattern = pattern;
    m_lstChildPattern.clear();

    // 将匹配字串，转换为分隔符
    QRegExp patternExp("%\\{[^%]*\\}");

    int pos = 0;
    while ((pos = patternExp.indexIn(m_strParsePattern, pos)) != -1)
    {
        int length = patternExp.matchedLength();
        QString matchStr = pattern.mid(pos, length);
        if (!m_hashPattern.contains(matchStr))
        {
//            qDebug() << Q_FUNC_INFO << "未匹配的子串";
        }
        else
        {
            m_lstChildPattern << m_hashPattern.value(matchStr);
        }
        pos += length;
    }

    // 替换所有子串为分隔符
    m_strParsePattern.replace(patternExp, QString(m_cUnitSeparator));
}

/*!
   \brief 清空匹配信息
 */
void LogParser::clearPattern(void)
{
    m_lstChildPattern.clear();
    m_strParsePattern.clear();
}

/*!
   \brief 取得匹配字串文本
        此文本信息可用于标识列信息
 */
QStringList LogParser::getChildPatternText(void) const
{
    return m_lstChildPattern;
}

/*!
   \brief 返回匹配子串文本计数
 */
int LogParser::childPatternCount(void) const
{
    return m_lstChildPattern.size();
}

/*!
   \brief 根据传入的源数据及匹配子串解析数据，取得每个子串的具体数据。
   \sa setPattern()
 */
QStringList LogParser::parseString(const QString &source) const
{
    if (source.isEmpty())
    {
        return QStringList();
    }

    // 匹配规则的偏移
    int pOfs = 0;
    // 源数据的偏移
    int sOfs = 0;

    // 匹配的字符串列表
    QList<QString>  matchList;

    while (pOfs < m_strParsePattern.size() && sOfs < source.size())
    {
        if (m_strParsePattern.at(pOfs) != m_cUnitSeparator)
        {
            if (source.at(sOfs) != m_strParsePattern.at(pOfs))
            {
                // 不对换行符进行处理
                if (source.at(sOfs) == '\n')
                {
                    sOfs++;
                    continue;
                }
                else
                {
                    break;
                }
            }
            pOfs++;
            sOfs++;
        }
        else
        {
            bool find = false;
            int i = sOfs;
            for (; i < source.size(); ++i)
            {
                // \t 为字符串分隔符
                if (source.at(i) == '\t')
                {
                    find = true;
                    break;
                }
            }
            if (find)
            {
                matchList.append(source.mid(sOfs, i - sOfs));
                sOfs = i + 1;
            }
            pOfs++;
        }
    }

    return matchList;
}
