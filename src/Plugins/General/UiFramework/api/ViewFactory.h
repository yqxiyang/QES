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
    /**
     * @brief 析构视图工厂
     *
     * 工厂对象由注册方负责释放，manager 不持有其所有权。
     */
    virtual ~ViewFactory();

    /**
     * @brief 创建视图内容
     * @param parent 新建 QWidget 的父对象，可为空
     * @return 新建的 QWidget；创建失败返回 nullptr
     * @note 成功后所有权转交 Qt 父对象体系
     */
    virtual QWidget* create(QWidget* parent) = 0;

    /**
     * @brief 获取工厂产出的类名
     * @return 类名字符串，供日志与契约自检使用
     */
    virtual QString className() const = 0;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_VIEWFACTORY_H
