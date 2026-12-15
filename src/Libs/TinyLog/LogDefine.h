#ifndef LOGDEFINE_H
#define LOGDEFINE_H

#include <QColor>
#include <QFont>
#include <QEvent>

// 日志事件类型
enum LogEventType
{
    TextLog = QEvent::User + 1, // 文本日志
    NetLog,                     // 网络日志
    TipLog,                     // 日志提示
};

// 日志Item数据，保存不同类型的数据项
struct LogItemData
{
    int     m_nLevel;       // 日志等级
    QString m_Name;         // 名称
    QColor  m_TextColor;    // 文本颜色
    QColor  m_Background;   // 背景色
    QFont   m_TextFont;     // 文本字体
    int     m_nTimeout;     // 超时时间(Tips使用)

    LogItemData() : m_nLevel(0), m_nTimeout(1000) {}
    LogItemData(int lvl, QString name, QRgb f, QRgb b, const QFont &font, int tmo = 1000)
        : m_nLevel(lvl)
        , m_Name(name)
        , m_TextColor(QColor::fromRgb(f))
        , m_Background(QColor::fromRgb(b))
        , m_TextFont(font)
        , m_nTimeout(tmo) {}
};

#endif // LOGDEFINE_H
