#ifndef QES_FRAMELESS_TITLEBAR_PROVIDER_H
#define QES_FRAMELESS_TITLEBAR_PROVIDER_H

#include "Frameless_global.h"

namespace QES {
namespace frameless {

class TitleBar;

/**
 * @brief 标题栏访问接口
 *
 * 其他插件通过界面管理器注册表取得，不需要包含 Frameless 的实现头：
 * @code
 *   QES::frameless::TitleBarProvider* provider =
 *       dynamic_cast<QES::frameless::TitleBarProvider*>(QesApp->manager("frameless"));
 *   if (provider && provider->titleBar()) {
 *       provider->titleBar()->addRightWidget(new QLabel("电池电压"), "MyPlugin");
 *   }
 * @endcode
 *
 * @note 卸载插件时，请用相同的 owner 调用 removeByOwner（由 FramelessManager
 *       转发到 TitleBar），避免控件残留在已卸载的 DLL 上。
 */
class FRAMELESS_EXPORT TitleBarProvider
{
public:
    virtual ~TitleBarProvider();

    /// 当前标题栏；无边框未生效时返回 nullptr
    virtual TitleBar* titleBar() const = 0;

    /**
     * @brief 获取当前生效的提供者
     * @return 无边框插件已加载时返回其提供者，否则 nullptr
     * @note 用本函数替代 dynamic_cast：UiManager 不具备多态基类，
     *       跨 DLL 直接按接口转换不可靠。
     */
    static TitleBarProvider* instance();

    /// 内部使用：由无边框管理器在启用/卸载时登记与注销
    static void setInstance(TitleBarProvider* provider);
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_TITLEBAR_PROVIDER_H
