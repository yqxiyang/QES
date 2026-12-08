#ifndef QES_UI_CENTRALLISTENER_H
#define QES_UI_CENTRALLISTENER_H

#include "UiFramework_global.h"

#include <QString>

namespace QES {
namespace ui {

/**
 * @brief 中央页签区监听器
 *
 * 通过 CentralManager::addListener() 注册；回调遍历使用快照，
 * 允许在回调中注销自身。
 */
class UIFRAME_EXPORT CentralListener
{
public:
    virtual ~CentralListener();

    /// 用户交互关闭页签前询问：true 允许关闭，false 否决。默认允许。
    /// 插件卸载走强制移除路径，不会询问本回调。
    virtual bool onPageClosing(const QString& pageId);

    /// 当前页变化通知；空 id 表示已无任何页签。默认空实现。
    virtual void onCurrentPageChanged(const QString& pageId);
};

} // namespace ui
} // namespace QES

#endif // QES_UI_CENTRALLISTENER_H
