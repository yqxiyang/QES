#ifndef SETTINGS_GLOBAL_H
#define SETTINGS_GLOBAL_H

#include <QtCore/qglobal.h>

/**
 * @brief 设置插件导出宏
 *
 * SettingsPlugin 既是插件，也是"设置页注册表"的基础库：
 * 编译本工程时定义 SETTINGS_LIBRARY；引用方自动变为导入。
 */
#if defined(SETTINGS_LIBRARY)
#  define SETTINGS_EXPORT Q_DECL_EXPORT
#else
#  define SETTINGS_EXPORT Q_DECL_IMPORT
#endif

#endif // SETTINGS_GLOBAL_H
