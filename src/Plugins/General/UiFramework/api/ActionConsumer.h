#ifndef QES_UI_ACTIONCONSUMER_H
#define QES_UI_ACTIONCONSUMER_H

#include "UiFramework_global.h"

#include <QString>

namespace QES {
namespace ui {

/**
 * @brief 动作消费者接口
 *
 * 任何引用 ActionManager 动作的区域管理器（菜单/工具条/托盘菜单等）
 * 都应实现本接口：动作从仓库删除前，ActionManager 会遍历全部 manager，
 * 对实现了本接口者回调 detachAction() 摘除引用，避免悬垂指针。
 *
 * 新增区域只需实现本接口即可自动获得该能力，ActionManager 无需修改。
 */
class UIFRAME_EXPORT ActionConsumer
{
public:
    /**
     * @brief 析构动作消费者
     */
    virtual ~ActionConsumer();

    /**
     * @brief 动作即将从仓库删除，摘除本区域内的全部对应引用
     * @param actionId 即将删除的动作 id
     * @note 只摘除引用，不删除动作本体
     */
    virtual void detachAction(const QString& actionId) = 0;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_ACTIONCONSUMER_H
