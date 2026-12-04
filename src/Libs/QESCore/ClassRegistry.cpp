#include "ClassRegistry.h"
#include "Log.h"

#include <functional>
#include <thread>

namespace QES {
namespace fwdetail {

    namespace {

        // 注意：这个 TLS 必须只存在于 QESCore.dll 中。
        // 所有插件都通过 QESCore 导出的函数访问它。
        ClassRegistry* g_currentRegistry = nullptr;

        unsigned long long currentThreadToken()
        {
            return static_cast<unsigned long long>(
                std::hash<std::thread::id>()(std::this_thread::get_id()));
        }

    }

    ClassRegistry::ClassRegistry()
        : m_head(nullptr)
        , m_finalized(false)
    {
    }

    ClassRegistry::~ClassRegistry()
    {
        m_head = nullptr;
    }

    void ClassRegistry::add(TypeDescriptor* descriptor)
    {
        if (!descriptor || m_finalized)
            return;

        QES_LOGD("add class %s", descriptor->name);
        descriptor->next = m_head;
        m_head = descriptor;
    }


    void ClassRegistry::finalize()
    {
        if (m_finalized)
            return;

        m_entries.clear();
        for (TypeDescriptor* p = m_head;
             p != nullptr;
             p = p->next)
        {
            Entry entry;
            entry.name = p->name;
            entry.create = p->create;
            m_entries.push_back(entry);
        }
        m_finalized = true;
    }

    const std::vector<Entry>& ClassRegistry::entries() const
    {
        return m_entries;
    }

    std::string ClassRegistry::name() const
    {
        return m_name;
    }

    void ClassRegistry::setName(const std::string &name)
    {
        m_name = name;
    }

    void registerDescriptor(TypeDescriptor* descriptor)
    {
        ClassRegistry* registry = g_currentRegistry;

        if (!registry)
        {
            QES_LOGW("REG 注册失败：当前没有插件加载上下文");
            return;
        }

        registry->add(descriptor);
        QES_LOGD("registerDescriptor registry=%s thread=%llu ptr=%p",
                 registry->name().c_str(), currentThreadToken(),
                 static_cast<void*>(registry));
    }

    ClassRegistry* currentRegistry()
    {
        return g_currentRegistry;
    }

    ClassRegistry* exchangeCurrentRegistry(ClassRegistry* registry)
    {
        QES_LOGD("exchangeCurrentRegistry new=%p old=%p",
                 static_cast<void*>(registry), static_cast<void*>(g_currentRegistry));

        ClassRegistry* previous = g_currentRegistry;
        g_currentRegistry = registry;
        return previous;
    }

    RegistryScope::RegistryScope(ClassRegistry* registry)
        : m_previous(exchangeCurrentRegistry(registry))
    {
        QES_LOGD("RegistryScope enter registry=%p thread=%llu",
                 static_cast<void*>(registry), currentThreadToken());
    }

    RegistryScope::~RegistryScope()
    {
        exchangeCurrentRegistry(m_previous);
    }

} // namespace fwdetail
} // namespace QES
