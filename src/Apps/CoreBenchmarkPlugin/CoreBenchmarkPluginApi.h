#ifndef COREBENCH_PLUGIN_API_H
#define COREBENCH_PLUGIN_API_H

#include <QtGlobal>

namespace QES {
class Subscriber;
}

#if defined(CORE_BENCHMARK_PLUGIN_LIBRARY)
#define CORE_BENCHMARK_PLUGIN_EXPORT Q_DECL_EXPORT
#else
#define CORE_BENCHMARK_PLUGIN_EXPORT Q_DECL_IMPORT
#endif

typedef void (*CoreBenchNotifyCallback)(void* context, int value);
typedef int (*CoreBenchRequestCallback)(void* context, int value);

extern "C" CORE_BENCHMARK_PLUGIN_EXPORT QES::Subscriber* coreBenchCreateSubscriber(
    void* context,
    CoreBenchNotifyCallback notifyCallback,
    CoreBenchRequestCallback requestCallback);

extern "C" CORE_BENCHMARK_PLUGIN_EXPORT void coreBenchDestroySubscriber(
    QES::Subscriber* subscriber);

#endif // COREBENCH_PLUGIN_API_H
