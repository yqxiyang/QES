#ifndef QES_SETTINGS_PAGE_H
#define QES_SETTINGS_PAGE_H

#include "Settings_global.h"

#include <QList>
#include <QString>

#include <ViewFactory.h>

namespace QES {
namespace settings {

/**
 * @brief 设置页描述
 *
 * 任何插件都可以往设置对话框里加一页：注册一个工厂 + 标题，
 * 设置窗口打开时用工厂创建页面内容，放进 QTabWidget 的一个页签。
 *
 * 约定：
 *   - factory 生命周期归注册方，注册表只在打开设置时调用 create()；
 *   - 同 id 重复 addPage 会被忽略；要改内容用 updatePage()；
 *   - order 小的排在前面，相同 order 按 title 升序。
 */
struct SETTINGS_EXPORT SettingsPageDesc
{
    SettingsPageDesc();

    QString                 id;        ///< 唯一 id，建议 "插件名.页面名"
    QString                 title;     ///< 页签标题（中文）
    QString                 iconPath;  ///< 可选，页签图标资源路径；为空则无图标
    QES::ui::ViewFactory*   factory;   ///< 页面内容工厂（注册方持有）
    int                     order;     ///< 排序权重
};

/**
 * @brief 设置页注册表（SettingsPlugin 提供）
 *
 * 插件侧用法（通常在监听器 onWindowReady 里）：
 *   QES::settings::SettingsPageDesc page;
 *   page.id      = "net.transport";
 *   page.title   = "网络";
 *   page.factory = &m_netPageFactory;
 *   QES::settings::SettingsRegistry::instance()->addPage(page, ownerName());
 *
 * 运行期修改同一页（按钮状态变化、语言切换等）：
 *   page.title = "网络（已断开）";
 *   QES::settings::SettingsRegistry::instance()->updatePage(page);
 *
 * 插件卸载时调用 removeByOwner(ownerName()) 回收自己的页面。
 * 注册表只保存描述，不拥有工厂，也不负责创建 QWidget。
 *
 * @note 插件的 .pro 里声明 `DEPENDS = SettingsPlugin`，即可直接
 *       #include "SettingsPage.h" 并链接到本注册表。
 */
class SETTINGS_EXPORT SettingsRegistry
{
public:
    /// 全局唯一实例
    static SettingsRegistry* instance();

    /**
     * @brief 注册设置页
     * @param page  页面描述
     * @param owner 归属名（插件 json name），供卸载时整体回收
     * @return 注册成功返回 true；id 为空、工厂为空或已存在返回 false
     */
    bool addPage(const SettingsPageDesc& page, const QString& owner);

    /**
     * @brief 修改已注册的设置页（按 id 匹配）
     * @param page 新的页面描述（id 必须已注册；owner 保持不变）
     * @return 找到并更新返回 true
     *
     * 典型用途：页面标题随状态变化、换图标、替换页面工厂。
     */
    bool updatePage(const SettingsPageDesc& page);

    /// 按 id 注销
    bool removePage(const QString& id);

    /// 注销某个插件的全部页面
    void removeByOwner(const QString& owner);

    /// 是否已注册该 id
    bool contains(const QString& id) const;

    /// 取单个页面描述；未注册时返回 id 为空的描述
    SettingsPageDesc page(const QString& id) const;

    /// 全部页面（已按 order / title 排序）
    QList<SettingsPageDesc> pages() const;

private:
    SettingsRegistry();
    SettingsRegistry(const SettingsRegistry&);
    SettingsRegistry& operator=(const SettingsRegistry&);

    struct Entry
    {
        SettingsPageDesc page;
        QString          owner;
    };

    int indexOf(const QString& id) const;

    QList<Entry> m_entries;
};

} // namespace settings
} // namespace QES

#endif // QES_SETTINGS_PAGE_H
