#include "MethodRegistry.h"
#include "Log.h"

QES::FuncRegistry::~FuncRegistry()
{
    clear();
}

QES::FuncRegistry *QES::FuncRegistry::instance()
{
    static QES::FuncRegistry _instance;
    return  &_instance;
}

void QES::FuncRegistry::add(const QES::RouteKey& key, QES::HandlerBase *pWrapper)
{
    if (!pWrapper) {
        return;
    }

    std::lock_guard<std::mutex> lk(mtx);
    // 追加而不是覆盖：同一路由键下允许多个处理器并存
    table[key].push_back(pWrapper);

    QES_LOGD("register handler name=%s sig=%s wrapper=%p",
             key.name().c_str(), key.signature().c_str(), static_cast<void*>(pWrapper));
}

std::vector<QES::HandlerBase*> QES::FuncRegistry::find(const QES::RouteKey& key) const
{
    std::lock_guard<std::mutex> lk(mtx);
    std::map<QES::RouteKey, std::vector<QES::HandlerBase*> >::const_iterator it = table.find(key);
    if (it == table.end()) {
        return std::vector<QES::HandlerBase*>();
    }
    // 返回快照：调用方持锁外使用，期间允许继续注册/注销
    return it->second;
}

std::vector<QES::HandlerBase*> QES::FuncRegistry::findByName(const std::string& name) const
{
    std::vector<QES::HandlerBase*> result;

    std::lock_guard<std::mutex> lk(mtx);
    for (std::map<QES::RouteKey, std::vector<QES::HandlerBase*> >::const_iterator it = table.begin();
         it != table.end(); ++it) {
        if (it->first.name() == name) {
            result.insert(result.end(), it->second.begin(), it->second.end());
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

    std::lock_guard<std::mutex> lk(mtx);
    for (std::map<QES::RouteKey, std::vector<QES::HandlerBase*> >::const_iterator it = table.begin();
         it != table.end(); ++it) {
        for (std::size_t i = 0; i < it->second.size(); ++i) {
            const QES::HandlerBase* handler = it->second[i];
            if (!handler || classKey != handler->classKey()) {
                continue;
            }

            std::string text = it->first.name();
            text += "(";
            text += it->first.signature();
            text += ")";
            result.push_back(text);
        }
    }
    return result;
}

bool QES::FuncRegistry::contains(const QES::RouteKey& key) const
{
    std::lock_guard<std::mutex> lk(mtx);
    return table.find(key) != table.end();
}

bool QES::FuncRegistry::remove(const std::string& name, QES::HandlerBase *pWrapper)
{
    if (!pWrapper) {
        return false;
    }

    HandlerBase* removed = 0;
    {
        std::lock_guard<std::mutex> lk(mtx);

        std::map<RouteKey, std::vector<HandlerBase*> >::iterator iter = table.begin();
        for (; iter != table.end() && removed == 0; ++iter) {
            if (iter->first.name() != name) {
                continue;
            }

            std::vector<HandlerBase*>& bucket = iter->second;
            for (std::size_t i = 0; i < bucket.size(); ++i) {
                if (bucket[i] == pWrapper) {
                    bucket.erase(bucket.begin() + static_cast<std::ptrdiff_t>(i));
                    removed = pWrapper;
                    break;
                }
            }

            // 空桶直接删键；erase 之后 iter 失效，必须立刻跳出
            if (removed != 0 && bucket.empty()) {
                table.erase(iter);
                break;
            }
        }
    }

    // 包装器在锁外释放，避免其析构链回调本表造成死锁
    delete removed;

    if (removed != 0) {
        QES_LOGD("unregister handler name=%s wrapper=%p", name.c_str(),
                 static_cast<void*>(removed));
    }
    return removed != 0;
}

std::size_t QES::FuncRegistry::removeAll(const std::string& name)
{
    std::vector<HandlerBase*> removed;
    {
        std::lock_guard<std::mutex> lk(mtx);

        std::map<RouteKey, std::vector<HandlerBase*> >::iterator iter = table.begin();
        while (iter != table.end()) {
            if (iter->first.name() == name) {
                removed.insert(removed.end(), iter->second.begin(), iter->second.end());
                iter = table.erase(iter);
            } else {
                ++iter;
            }
        }
    }

    for (std::size_t i = 0; i < removed.size(); ++i) {
        delete removed[i];
    }

    QES_LOGD("unregister all handlers name=%s count=%d", name.c_str(),
             static_cast<int>(removed.size()));
    return removed.size();
}

std::size_t QES::FuncRegistry::size() const
{
    std::lock_guard<std::mutex> lk(mtx);
    return table.size();
}

void QES::FuncRegistry::clear()
{
    std::lock_guard<std::mutex> lk(mtx);
    for (std::map<QES::RouteKey, std::vector<QES::HandlerBase*> >::iterator it = table.begin();
         it != table.end(); ++it) {
        for (std::size_t i = 0; i < it->second.size(); ++i) {
            delete it->second[i];
        }
    }
    table.clear();
}
