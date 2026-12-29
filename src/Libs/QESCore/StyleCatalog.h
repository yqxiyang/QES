#ifndef QES_STYLE_CATALOG_H
#define QES_STYLE_CATALOG_H

#include "QESCore_global.h"

#include <QString>
#include <QStringList>

namespace QES {

/**
 * @brief 皮肤目录的只读查询接口（给界面插件用）
 *
 * QssFileMonitor 继承本接口，插件只依赖这个轻量头文件，
 * 不需要包含带 ON/PB 宏的 Module 头（那会在插件侧重复生成事件注册代码）。
 *
 * 用法：
 *   QES::StyleCatalog* catalog = QES::styleCatalog();
 *   const QStringList ids = catalog->availableStyles();
 *   catalog->styleDisplayName(ids.first());
 */
class QESCORE_EXPORT StyleCatalog
{
public:
    virtual ~StyleCatalog();

    /// 全部可用皮肤 id（<bin>/style 下的目录名，按名称升序）
    virtual QStringList availableStyles() const = 0;

    /// 皮肤显示名称：json 的 displayName，缺省回落 name，再回落 id
    virtual QString styleDisplayName(const QString& styleId) const = 0;

    /// 皮肤说明：json 的 description，缺省为空
    virtual QString styleDescription(const QString& styleId) const = 0;

    /// 当前皮肤 id；未应用样式时为空
    virtual QString currentStyle() const = 0;
};

/// 取皮肤目录查询接口；Application 未创建时返回空指针
QESCORE_EXPORT StyleCatalog* styleCatalog();

} // namespace QES

#endif // QES_STYLE_CATALOG_H
