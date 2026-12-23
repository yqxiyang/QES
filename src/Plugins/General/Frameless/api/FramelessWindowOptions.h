#ifndef QES_FRAMELESS_WINDOW_OPTIONS_H
#define QES_FRAMELESS_WINDOW_OPTIONS_H

#include "Frameless_global.h"

#include <QString>

namespace QES {
namespace frameless {

/**
 * @brief 无边框窗口的外观与行为选项
 *
 * 各 Frameless* 类构造时可显式传入；未指定的字段取自 Frameless 插件参数
 * 注入的默认值（plugins.Frameless.*），因此"插件参数 + API"即可扩展外观。
 */
struct FRAMELESS_EXPORT FramelessWindowOptions
{
    bool    resizable      = true;  ///< 是否允许 8 向边缘缩放
    bool    minimizable    = true;  ///< 是否显示最小化按钮
    bool    maximizable    = true;  ///< 是否显示最大化/还原按钮
    int     resizeBorder   = 6;     ///< 边缘热区宽度（像素）
    int     titleBarHeight = 32;    ///< 标题栏高度（像素）
    QString title;                  ///< 标题文本，空则用 windowTitle
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_WINDOW_OPTIONS_H
