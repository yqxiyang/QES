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

bool QES::FuncRegistry::contains(const QES::RouteKey& key) const
{
    std::lock_guard<std::mutex> lk(mtx);
    return table.find(key) != table.end();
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
