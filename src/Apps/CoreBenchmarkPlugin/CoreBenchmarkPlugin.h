#ifndef COREBENCH_PLUGIN_H
#define COREBENCH_PLUGIN_H

#include <QObject>
#include <QESCore/MethodRegistry.h>
#include <QESCore/Module.h>
#include "CoreBenchmarkPluginApi.h"

class CoreBenchmarkPlugin : public QObject
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qes.CoreBenchmarkPlugin/1.0" FILE "CoreBenchmarkPlugin.json")

public:
    explicit CoreBenchmarkPlugin(QObject* parent = nullptr) : QObject(parent) {}
};

class CoreBenchmarkDllSubscriber : public QES::Module
{
public:
    CoreBenchmarkDllSubscriber(void* context,
                               CoreBenchNotifyCallback notifyCallback,
                               CoreBenchRequestCallback requestCallback)
        : m_context(context)
        , m_notifyCallback(notifyCallback)
        , m_requestCallback(requestCallback)
    {
    }

    ON(dllIntNotify, onInt)
    ON(dllIntRequest, onRequest)

    void onInt(int value)
    {
        m_notifyCallback(m_context, value);
    }

    int onRequest(int value)
    {
        return m_requestCallback(m_context, value);
    }

    void* m_context;
    CoreBenchNotifyCallback m_notifyCallback;
    CoreBenchRequestCallback m_requestCallback;
};

#endif // COREBENCH_PLUGIN_H
