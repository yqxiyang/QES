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

// ======================================================
// MSVC 警告抑制
//
// C4251：导出的类里含 STL 成员（std::vector / std::map / std::string /
//   std::mutex）。插件与宿主必须用同一编译器、同一 CRT、同一 Qt 版本构建
//   （Qt 插件 ABI 的硬性要求），此时 STL 模板的布局与分配器实现完全一致，
//   跨 DLL 使用是安全的，这条警告属于误报。
//   要彻底消除只能把 ClassRegistry / FuncRegistry / EventBusManager 改成
//   PIMPL（d 指针），三个核心类都要拆成两半，收益远小于代价，故不做。
// ======================================================
#if defined(_MSC_VER)
#  pragma warning(disable: 4251)
#endif

#endif // QESCORE_GLOBAL_H
