#include "PermissionGuard.h"

#include "PermissionManager.h"
#include "PermissionRegistry.h"

#include <QWidget>

namespace Permission {
namespace {

/// 控件权限守卫：作为控件的 QObject 子对象，控件销毁时自动回收。
/// 监听 Manager 的激活状态与数据变化信号，重新计算控件显隐。
class WidgetPermissionGuard : public QObject
{
public:
    WidgetPermissionGuard(QWidget* widget, const QString& key)
        : QObject(widget)
        , m_widget(widget)
        , m_key(key)
    {
        PermissionManager* mgr = PermissionManager::instance();
        connect(mgr, &PermissionManager::activeChanged, this,
                [this](bool) { apply(); });
        connect(mgr, &PermissionManager::bypassChanged, this,
                [this](bool) { apply(); });
        connect(mgr, &PermissionManager::dataChanged, this,
                [this](const QString&) { apply(); });
        connect(mgr, &PermissionManager::ready, this,
                [this](const QString&) { apply(); });
        apply();
    }

private:
    void apply()
    {
        if (!m_widget)
            return;
        PermissionManager* mgr = PermissionManager::instance();
        // 只有合法解锁串跳过（bypass）时放行；核心未激活/启动失败一律隐藏（fail-closed）
        const bool allowed = mgr->isBypassed()
                || (mgr->isActive() && mgr->hasPermission(m_key));
        // 记录权限期望的显隐状态：工具目录弹层据此控制整行显隐，
        // 避免 QTreeWidget 隐藏行时反向改掉控件的 isHidden() 形成互相锁死
        m_widget->setProperty("qesPermissionAllowed", allowed);
        m_widget->setVisible(allowed);
    }

    QWidget* m_widget = nullptr;
    QString  m_key;
};

} // namespace

QObject* bindWidgetPermission(QWidget* widget, const QString& key,
                              const QString& displayName, PermissionType type,
                              const QString& parentKey, const QString& description)
{
    const QString trimmedKey = key.trimmed();
    if (trimmedKey.isEmpty())
        return nullptr;

    PermissionPoint point;
    point.permissionKey       = trimmedKey;
    point.permissionPointName = displayName.trimmed().isEmpty()
            ? trimmedKey : displayName.trimmed();
    point.permissionType      = type;
    point.parentKey           = parentKey.trimmed();
    point.description         = description;
    if (PermissionRegistry::instance().registerPoint(point))
        PermissionManager::instance()->notifyPermissionPointsChanged();

    if (!widget)
        return nullptr;
    return new WidgetPermissionGuard(widget, trimmedKey);
}

} // namespace Permission
