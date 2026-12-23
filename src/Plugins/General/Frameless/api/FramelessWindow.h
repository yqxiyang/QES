#ifndef QES_FRAMELESS_WINDOW_H
#define QES_FRAMELESS_WINDOW_H

/**
 * @brief 兼容汇总头
 *
 * 三个无边框窗口类已各自独立成文件，本头仅做汇总，方便旧代码继续
 * 用单一 include 拿到选项与全部窗口类型：
 *   #include "Plugins/General/Frameless/FramelessWindow.h"
 *
 * 也可以按需只包含：
 *   FramelessWindowOptions.h / FramelessWidget.h
 *   FramelessDialog.h       / FramelessMessageBox.h
 */
#include "FramelessWindowOptions.h"
#include "FramelessWidget.h"
#include "FramelessDialog.h"
#include "FramelessMessageBox.h"

#endif // QES_FRAMELESS_WINDOW_H
