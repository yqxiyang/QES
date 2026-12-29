#ifndef QES_UI_MANAGER_FACTORY_REGISTRY_H
#define QES_UI_MANAGER_FACTORY_REGISTRY_H

#include "UiFramework_global.h"

#include <QList>
#include <QString>
#include <functional>

namespace QES {
namespace ui {

class AppWindow;
class UiManager;

/**
 * @brief 界面管理器工厂描述（UiFramework 扩展点）
 *
 * 插件可注册自己的 UiManager 工厂，由框架在主界面就绪后按 order 创建并
 * 挂载，无需修改 UiFrameworkPlugin 的装配代码：
 *   QES::ui::ManagerFactoryDesc d;
 *   d.id      = "my.panel";
 *   d.factory = [](QES::ui::AppWindow& shell) { return new MyPanelManager(&shell); };
 *   QES::ui::ManagerFactoryRegistry::instance()->registerFactory(d, ownerName());
 * 卸载时调用 removeByOwner(ownerName())（已挂载的 manager 由
 * AppWindow::removeByOwner(ownerName()) 一并回收）。
 */
struct UIFRAME_EXPORT ManagerFactoryDesc
{
    QString id;      ///< 管理器唯一 id，应与 UiManager::id() 一致
    int     order;   ///< 创建顺序，小者先；同权重按注册顺序
    /// 创建管理器；返回对象的所有权交给 AppWindow::addManager
    std::function<UiManager*(AppWindow& shell)> factory;

    ManagerFactoryDesc();
};

/**
 * @brief 界面管理器工厂注册表（按 owner 归属回收）
 *
 * AppWindow 就绪（内置区域已装配）后注册的工厂会立即创建；
 * 未就绪时由 AppListener::onWindowReady 末尾统一 createAll。
 */
class UIFRAME_EXPORT ManagerFactoryRegistry
{
public:
    static ManagerFactoryRegistry* instance();

    /// 注册工厂；id 为空、factory 为空或 id 重复返回 false
    bool registerFactory(const ManagerFactoryDesc& desc, const QString& owner);
    /// 按 id 注销工厂（已挂载的 manager 仍由 AppWindow 管理）
    bool unregisterFactory(const QString& id);
    /// 注销某个插件的全部工厂，返回注销数量
    int  removeByOwner(const QString& owner);
    bool contains(const QString& id) const;
    /// 按 order 创建尚未创建的工厂并挂载到 shell；返回本次创建数量
    int  createAll(AppWindow& shell);

private:
    struct Entry
    {
        ManagerFactoryDesc desc;
        QString            owner;
        bool               created;
    };

    ManagerFactoryRegistry();
    ~ManagerFactoryRegistry() = default;

    QList<Entry> m_entries;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_MANAGER_FACTORY_REGISTRY_H
