#include "CoreBenchmarkPlugin.h"

extern "C" CORE_BENCHMARK_PLUGIN_EXPORT QES::Subscriber* coreBenchCreateSubscriber(
    void* context,
    CoreBenchNotifyCallback notifyCallback,
    CoreBenchRequestCallback requestCallback)
{
    return new CoreBenchmarkDllSubscriber(context, notifyCallback, requestCallback);
}

extern "C" CORE_BENCHMARK_PLUGIN_EXPORT void coreBenchDestroySubscriber(
    QES::Subscriber* subscriber)
{
    delete subscriber;
}
