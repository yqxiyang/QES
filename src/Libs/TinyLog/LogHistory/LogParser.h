#ifndef LOGPARSER_H
#define LOGPARSER_H

#include <QString>
#include <QList>
#include <QStringList>
#include <QHash>
#include <QSharedPointer>

// 日志解析器
class LogParser
{
public:
    typedef QSharedPointer<LogParser> Ptr;

    LogParser(void);
    ~LogParser(void);

    // 设置解析规则
    void setPattern(const QString &pattern);
    // 清空解析规则
    void clearPattern(void);
    // 取得解析规则对应的子串名称
    QStringList getChildPatternText(void) const;
    // 匹配字串的个数
    int childPatternCount(void) const;

    // 解析源数据字符串
    QStringList parseString(const QString &source) const;

private:
    char                    m_cUnitSeparator;   // 分隔符
    QHash<QString, QString> m_hashPattern;      // 匹配映射 匹配字串->文本信息

    QString         m_strParsePattern;      // 解析匹配字串
    QStringList     m_lstChildPattern;      // 匹配的子串
};

#endif // LOGPARSER_H
