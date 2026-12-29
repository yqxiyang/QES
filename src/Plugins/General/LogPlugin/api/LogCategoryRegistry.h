#ifndef QES_LOG_CATEGORY_REGISTRY_H
#define QES_LOG_CATEGORY_REGISTRY_H

#include <QtCore/qglobal.h>

#if defined(LOGPLUGIN_LIBRARY)
#  define LOGPLUGIN_EXPORT Q_DECL_EXPORT
#else
#  define LOGPLUGIN_EXPORT Q_DECL_IMPORT
#endif

#include <QList>
#include <QString>
#include <functional>

class QWidget;

namespace QES {
namespace log {

/**
 * @brief 日志分类页描述（日志窗口扩展点）
 *
 * 任何插件都可以往日志 dock 里加自己的日志页：填写描述并调用
 * LogCategoryRegistry::instance()->registerCategory(desc, ownerName())，
 * 日志窗口打开时由工厂创建内容控件作为独立页签；不注册时窗口保持
 * 原有 TinyLog 单页视图，行为不变。
 */
struct LOGPLUGIN_EXPORT LogCategoryDesc
{
    QString id;       ///< 唯一 id，建议 "插件名.分类"
    QString title;    ///< 页签标题
    int     order;    ///< 排序权重，小者在前

    LogCategoryDesc();
    /// 创建页签内容控件；parent 为页签父对象，返回指针的控制权交给页签
    std::function<QWidget*(QWidget* parent)> factory;
};

/**
 * @brief 日志分类注册表（LogPlugin 提供，按 owner 归属回收）
 */
class LOGPLUGIN_EXPORT LogCategoryRegistry
{
public:
    static LogCategoryRegistry* instance();

    /// 注册分类；id 为空或 factory 为空返回 false，同 id 重复注册被拒绝
    bool registerCategory(const LogCategoryDesc& desc, const QString& owner);
    /// 注销单个分类
    bool unregisterCategory(const QString& id);
    /// 注销某个插件的全部分类，返回注销数量
    int  removeByOwner(const QString& owner);
    /// 已注册分类（按 order 稳定排序）
    QList<LogCategoryDesc> categories() const;
    bool contains(const QString& id) const;

private:
    struct Entry
    {
        LogCategoryDesc desc;
        QString         owner;
    };

    LogCategoryRegistry();
    ~LogCategoryRegistry() = default;

    QList<Entry> m_entries;
};

} // namespace log
} // namespace QES

#endif // QES_LOG_CATEGORY_REGISTRY_H
