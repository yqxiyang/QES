#include "MethodRegistry.h"
#include "DispatchLifetime.h"
#include "Log.h"

#include <string>
#include <utility>

QES::FuncRegistry::~FuncRegistry()
{
    clear();
}

QES::FuncRegistry* QES::FuncRegistry::instance()
{
    static QES::FuncRegistry instance;
    return &instance;
}

void QES::FuncRegistry::add(const QES::RouteKey& key, QES::HandlerBase* pWrapper)
{
    add(QES::RouteRegistry::instance()->intern(key), pWrapper);
}

void QES::FuncRegistry::add(const QES::RouteToken& token, QES::HandlerBase* pWrapper)
{
    if (!pWrapper) {
        return;
    }

    // 从调用起接管所有权；即使 token 无效也不会泄漏包装器。
    const std::shared_ptr<detail::HandlerSlot> slot =
        std::make_shared<detail::HandlerSlot>(pWrapper);
    if (!token.valid()) {
        return;
    }

    std::lock_guard<std::mutex> lk(mtx);
    if (table.size() <= token.id) {
        table.resize(static_cast<std::size_t>(token.id) + 1);
    }

    HandlerBucket& bucket = table[token.id];
    bucket.key = *token.descriptor;

    // ON/PB 宏的静态注册器定义在头文件中：包含该头的每个插件 DLL 都会
    // 在静态初始化期各注册一次，而 dispatchCore 按 handler × subscriber
    // 笛卡尔积派发，重复 handler 会把一次事件的回调放大成 N 次。
    // 在此汇聚点按 (routeId, classKey, 事件名) 去重：同一成员处理器在
    // 进程内只保留一份；静态/自由函数 classKey 为空，不参与去重。
    // 注意：同一类对同一事件(含签名)只应有一个处理函数，与 ON 宏语义一致。
    if (pWrapper->isMember()) {
        const std::string classKey = pWrapper->classKey();
        if (!classKey.empty()) {
            const std::string eventName = token.descriptor->name();
            for (std::size_t i = 0; i < bucket.handlers.size(); ++i) {
                detail::HandlerSlot::Lease lease = bucket.handlers[i]->acquire();
                if (lease && lease->isMember()
                    && classKey == lease->classKey()
                    && eventName == lease->name()) {
                    return; // 局部 slot 析构回收 pWrapper，重复项不入库
                }
            }
        }
    }

    bucket.handlers.push_back(slot);
    generation.fetch_add(1, std::memory_order_release);

    QES_LOGD("register handler name=%s sig=%s wrapper=%p",
             bucket.key.name().c_str(), bucket.key.signature().c_str(),
             static_cast<void*>(pWrapper));
}

std::vector<QES::HandlerBase*> QES::FuncRegistry::find(QES::RouteId routeId) const
{
    const std::vector<std::shared_ptr<detail::HandlerSlot> > handlerSnapshot = handlerSlots(routeId);
    std::vector<QES::HandlerBase*> result;
    result.reserve(handlerSnapshot.size());
    for (std::size_t i = 0; i < handlerSnapshot.size(); ++i) {
        detail::HandlerSlot::Lease lease = handlerSnapshot[i]->acquire();
        if (lease) {
            result.push_back(lease.get());
        }
    }
    return result;
}

std::vector<QES::HandlerBase*> QES::FuncRegistry::find(const QES::RouteKey& key) const
{
    return find(QES::RouteRegistry::instance()->find(key).id);
}

std::vector<std::shared_ptr<QES::detail::HandlerSlot> >
QES::FuncRegistry::handlerSlots(QES::RouteId routeId) const
{
    std::lock_guard<std::mutex> lk(mtx);
    if (routeId == 0 || table.size() <= routeId) {
        return std::vector<std::shared_ptr<detail::HandlerSlot> >();
    }
    return table[routeId].handlers;
}

std::uint64_t QES::FuncRegistry::handlerGeneration() const
{
    return generation.load(std::memory_order_acquire);
}

std::vector<QES::HandlerBase*> QES::FuncRegistry::findByName(const std::string& name) const
{
    std::vector<std::shared_ptr<detail::HandlerSlot> > handlerSnapshot;
    {
        std::lock_guard<std::mutex> lk(mtx);
        for (std::size_t i = 0; i < table.size(); ++i) {
            if (table[i].key.name() == name) {
                handlerSnapshot.insert(handlerSnapshot.end(), table[i].handlers.begin(), table[i].handlers.end());
            }
        }
    }

    std::vector<QES::HandlerBase*> result;
    result.reserve(handlerSnapshot.size());
    for (std::size_t i = 0; i < handlerSnapshot.size(); ++i) {
        detail::HandlerSlot::Lease lease = handlerSnapshot[i]->acquire();
        if (lease) {
            result.push_back(lease.get());
        }
    }
    return result;
}

std::vector<std::string> QES::FuncRegistry::handlersOf(const std::string& classKey) const
{
    std::vector<std::string> result;
    if (classKey.empty()) {
        return result;
    }

    typedef std::pair<RouteKey, std::shared_ptr<detail::HandlerSlot> > NamedSlot;
    std::vector<NamedSlot> handlerSnapshot;
    {
        std::lock_guard<std::mutex> lk(mtx);
        for (std::size_t i = 0; i < table.size(); ++i) {
            const HandlerBucket& bucket = table[i];
            for (std::size_t j = 0; j < bucket.handlers.size(); ++j) {
                handlerSnapshot.push_back(NamedSlot(bucket.key, bucket.handlers[j]));
            }
        }
    }

    for (std::size_t i = 0; i < handlerSnapshot.size(); ++i) {
        detail::HandlerSlot::Lease lease = handlerSnapshot[i].second->acquire();
        if (!lease || classKey != lease->classKey()) {
            continue;
        }

        std::string text = handlerSnapshot[i].first.name();
        text += "(";
        text += handlerSnapshot[i].first.signature();
        text += ")";
        result.push_back(text);
    }
    return result;
}

bool QES::FuncRegistry::contains(const QES::RouteKey& key) const
{
    const QES::RouteId id = QES::RouteRegistry::instance()->find(key).id;
    std::lock_guard<std::mutex> lk(mtx);
    return id != 0 && id < table.size() && !table[id].handlers.empty();
}

bool QES::FuncRegistry::remove(const std::string& name, QES::HandlerBase* pWrapper)
{
    if (!pWrapper) {
        return false;
    }

    std::shared_ptr<detail::HandlerSlot> removed;
    {
        std::lock_guard<std::mutex> lk(mtx);
        for (std::size_t route = 0; route < table.size() && !removed; ++route) {
            HandlerBucket& entry = table[route];
            if (entry.key.name() != name) {
                continue;
            }

            std::vector<std::shared_ptr<detail::HandlerSlot> >& bucket = entry.handlers;
            for (std::size_t i = 0; i < bucket.size(); ++i) {
                if (bucket[i]->owns(pWrapper)) {
                    removed = bucket[i];
                    bucket.erase(bucket.begin() + static_cast<std::ptrdiff_t>(i));
                    break;
                }
            }

            if (removed && bucket.empty()) {
                entry.key = RouteKey();
            }
        }
        if (removed) {
            generation.fetch_add(1, std::memory_order_release);
        }
    }

    if (!removed) {
        return false;
    }

    // 先禁止新租约并等待 accepts()/invoke() 排空，再析构 handler 本体。
    removed->closeAndWait();
    QES_LOGD("unregister handler name=%s wrapper=%p", name.c_str(),
             static_cast<void*>(pWrapper));
    return true;
}

std::size_t QES::FuncRegistry::removeAll(const std::string& name)
{
    std::vector<std::shared_ptr<detail::HandlerSlot> > removed;
    {
        std::lock_guard<std::mutex> lk(mtx);
        for (std::size_t route = 0; route < table.size(); ++route) {
            HandlerBucket& entry = table[route];
            if (entry.key.name() == name) {
                removed.insert(removed.end(), entry.handlers.begin(), entry.handlers.end());
                entry.handlers.clear();
                entry.key = RouteKey();
            }
        }
        if (!removed.empty()) {
            generation.fetch_add(1, std::memory_order_release);
        }
    }

    for (std::size_t i = 0; i < removed.size(); ++i) {
        removed[i]->closeAndWait();
    }

    QES_LOGD("unregister all handlers name=%s count=%d", name.c_str(),
             static_cast<int>(removed.size()));
    return removed.size();
}

std::size_t QES::FuncRegistry::size() const
{
    std::size_t count = 0;
    std::lock_guard<std::mutex> lk(mtx);
    for (std::size_t i = 0; i < table.size(); ++i) {
        if (!table[i].handlers.empty()) {
            ++count;
        }
    }
    return count;
}

void QES::FuncRegistry::clear()
{
    std::vector<std::shared_ptr<detail::HandlerSlot> > removed;
    {
        std::lock_guard<std::mutex> lk(mtx);
        for (std::size_t i = 0; i < table.size(); ++i) {
            removed.insert(removed.end(), table[i].handlers.begin(), table[i].handlers.end());
        }
        table.clear();
        if (!removed.empty()) {
            generation.fetch_add(1, std::memory_order_release);
        }
    }

    for (std::size_t i = 0; i < removed.size(); ++i) {
        removed[i]->closeAndWait();
    }
}
