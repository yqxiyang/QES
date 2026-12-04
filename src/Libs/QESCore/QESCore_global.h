#ifndef QESCORE_GLOBAL_H
#define QESCORE_GLOBAL_H

// ======================================================
// 导出宏：本文件不包含任何 Qt 头文件，
// 保证事件总线等框架核心与 Qt 完全解耦。
// ======================================================

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(QESCORE_LIBRARY)
#    define QESCORE_EXPORT __declspec(dllexport)
#  else
#    define QESCORE_EXPORT __declspec(dllimport)
#  endif
#else
#  if defined(QESCORE_LIBRARY)
#    define QESCORE_EXPORT __attribute__((visibility("default")))
#  else
#    define QESCORE_EXPORT
#  endif
#endif

#endif // QESCORE_GLOBAL_H
