#ifndef QES_UI_VIEWFACTORY_H
#define QES_UI_VIEWFACTORY_H

#include "UiFramework_global.h"

#include <QString>

class QWidget;

namespace QES {
namespace ui {

/**
 * @brief 视图工厂
 *
 * 界面插件唯一需要接触 Qt 的地方：由它产出一个 QWidget。
 * 供 Dock / 中央页签 / 状态栏及任何外部 UiManager 共用。
 *
 * 约定：
 *   - 工厂对象生命周期归注册方，manager 只在 create() 调用期间使用它；
 *   - 创建成功后 QWidget 所有权转交 Qt 父对象体系；
 *   - 创建失败返回 nullptr，manager 不得留下空页签、空 Dock 等残留。
 */
struct UIFRAME_EXPORT ViewFactory
{
    virtual ~ViewFactory();
    virtual QWidget* create(QWidget* parent) = 0;
    /// 供日志与契约自检使用
    virtual QString className() const = 0;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_VIEWFACTORY_H
