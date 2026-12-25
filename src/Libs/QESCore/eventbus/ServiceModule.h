#ifndef QES_SERVICEMODULE_H
#define QES_SERVICEMODULE_H
#include "Module.h"

#include <functional>

namespace QES {

/**
 * @brief 服务类基类：handler 自动在后台线程池线程执行（插件零线程声明）
 * @note 析构前必须先 shutdown()；本类析构归还线程池槽位（release）。
 */
class QESCORE_EXPORT ServiceModule : public Module
{
public:
    /// 投递到本模块所属后台线程执行的裸任务（不经过事件名/签名登记）
    typedef std::function<void()> Task;

    ServiceModule();                                       // 轮询分配一个线程池槽位
    explicit ServiceModule(const std::string& threadName); // 指定具名线程
    ~ServiceModule() override;

    /**
     * @brief 把任务投递到本 ServiceModule 绑定的后台线程执行
     *
     * 用于「同一插件内已经拿到对象、直接接口调用」的场景：调用方不必为了
     * 换线程而声明 ON/PB 事件，也不必自建线程；任务仍由框架线程池的
     * 具名总线驱动。shutdown() 之后拒绝投递。
     * @note 任务内捕获的对象生命周期由调用方负责（可用存活标记保护）。
     */
    void postTask(const Task& task);

    ServiceModule(const ServiceModule&) = delete;
    ServiceModule& operator=(const ServiceModule&) = delete;

private:
    /// 内部传递：acquire 返回的总线与线程名（头文件不依赖 EventBus.h）
    struct Slot
    {
        EventBus* bus;
        std::string name;
    };
    explicit ServiceModule(const Slot& slot);
    static Slot acquirePoolSlot();
    static Slot acquireNamedSlot(const std::string& name);
    std::string m_threadName;
};

} // namespace QES
#endif // QES_SERVICEMODULE_H
