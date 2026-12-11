#ifndef UI_FRAMEWORK_GLOBAL_H
#define UI_FRAMEWORK_GLOBAL_H

#include <QtCore/qglobal.h>

/**
 * @brief UI 框架导出宏
 *
 * 本目录既是 UiFrameworkPlugin 插件，也是后续界面插件依赖的"基础 UI 框架"。
 * 编译本工程时定义 UIFRAME_LIBRARY；引用方自动变为导入。
 */
#if defined(UIFRAME_LIBRARY)
#  define UIFRAME_EXPORT Q_DECL_EXPORT
#else
#  define UIFRAME_EXPORT Q_DECL_IMPORT
#endif

#endif // UI_FRAMEWORK_GLOBAL_H
