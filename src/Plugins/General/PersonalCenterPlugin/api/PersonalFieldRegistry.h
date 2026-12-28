#ifndef QES_PERSONAL_FIELD_REGISTRY_H
#define QES_PERSONAL_FIELD_REGISTRY_H

#include <QtCore/qglobal.h>

#if defined(PERSONALCENTER_LIBRARY)
#  define PERSONALCENTER_EXPORT Q_DECL_EXPORT
#else
#  define PERSONALCENTER_EXPORT Q_DECL_IMPORT
#endif

#include "PermissionTypes.h"

#include <QList>
#include <QString>
#include <functional>

class QWidget;

namespace QES {
namespace personal {

/**
 * @brief 个人中心扩展字段描述（扩展点）
 *
 * 其它插件可往个人中心对话框追加自己的资料行，无需修改本插件：
 *   QES::personal::PersonalFieldDesc d;
 *   d.id      = "MyPlugin.dept";
 *   d.label   = "部门";
 *   d.factory = [](QWidget* parent) { return new QLabel("-", parent); };
 *   d.updater = [](QWidget* w, const UserInfo& u) { ... };
 *   QES::personal::PersonalFieldRegistry::instance()->registerField(d, ownerName());
 * 卸载时调用 removeByOwner(ownerName()) 回收。
 */
struct PERSONALCENTER_EXPORT PersonalFieldDesc
{
    QString id;      ///< 唯一 id，建议 "插件名.字段名"
    QString label;   ///< 表单标签（为空时显示 id）
    int     order;   ///< 排序权重，小者在前
    /// 创建字段控件（parent 为扩展信息分组）
    std::function<QWidget*(QWidget* parent)> factory;
    /// 用户快照刷新时回调（可选），用于把最新 UserInfo 反馈到字段控件
    std::function<void(QWidget* widget, const UserInfo& user)> updater;

    PersonalFieldDesc();
};

/**
 * @brief 个人中心扩展字段注册表（按 owner 归属回收）
 *
 * 无注册时不创建「扩展信息」分组，对话框与原来一致。
 */
class PERSONALCENTER_EXPORT PersonalFieldRegistry
{
public:
    static PersonalFieldRegistry* instance();

    /// 注册字段；id 为空、factory 为空或 id 重复返回 false
    bool registerField(const PersonalFieldDesc& desc, const QString& owner);
    /// 按 id 注销
    bool unregisterField(const QString& id);
    /// 注销某个插件的全部字段，返回注销数量
    int  removeByOwner(const QString& owner);
    /// 已注册字段（按 order 稳定排序）
    QList<PersonalFieldDesc> fields() const;
    bool contains(const QString& id) const;

private:
    struct Entry
    {
        PersonalFieldDesc desc;
        QString           owner;
    };

    PersonalFieldRegistry();
    ~PersonalFieldRegistry() = default;

    QList<Entry> m_entries;
};

} // namespace personal
} // namespace QES

#endif // QES_PERSONAL_FIELD_REGISTRY_H
