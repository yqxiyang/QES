#ifndef EVENTBUS_H
#define EVENTBUS_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <QDebug>
#include "QESCore_global.h"
#include "AnyType.h"
#include "Event.h"
#include "Subscriber.h"

namespace QES {

/**
 * @brief 单线程总线：只管"本线程的订阅者登记"和"把任务送回本线程"
 *
 * 事件的跨线程路由由 EventBusManager 负责，见 dispatchEvent() / requestEvent()。
 *
 * 总线有两种驱动方式：
 *   1. 自动（默认）：创建后自带一个驱动线程，循环消费自己的队列，
 *      使用方完全不用关心线程；
 *   2. 手动：由外部周期调用 processEvents()（Qt 主线程用 QTimer 泵，
 *      保证界面订阅仍在 GUI 线程执行）。
 */
class EventBus
{
public:
    /// 投递到本总线执行线程的任务
    typedef std::function<void()> Task;

    EventBus();
    virtual ~EventBus() = default;

    void addSubObject(Subscriber *subScriber);
    void removeSubObject(Subscriber *subScriber);
    bool containsSubObject(Subscriber *subScriber) const;

    std::list<Subscriber *> find(const std::string & name);
    std::vector<Subscriber *> subscribers() const;

    /// 内部计划构建快照：只共享生命周期控制块。
    std::vector<std::shared_ptr<detail::SubscriberDispatchState> > dispatchStates() const;

    /**
     * @brief 把任务投递到本总线
     * @note 自动驱动模式下任务由总线自己的驱动线程执行；
     *       手动模式下需要外部调用 processEvents() 才会执行。
     */
    virtual void post(const Task &task) = 0;

    /**
     * @brief 非阻塞处理本总线已投递的任务
     * @return 本次处理的任务数量
     */
    virtual int processEvents() { return 0; }

    /**
     * @brief 本总线的执行线程：投递的任务最终在这个线程里运行
     * @note 订阅者靠它决定就地调用还是跨线程投递；
     *       自动驱动模式下是驱动线程，手动模式下是创建线程。
     */
    virtual std::thread::id threadId() const;

protected:
    std::thread::id        m_threadId; ///< 手动模式下的执行线程（创建线程）
    mutable std::mutex     m_mtx;      ///< 保护 m_subList
    std::list<std::shared_ptr<detail::SubscriberDispatchState> > m_subList;
};

class EventBase;

/**
 * @brief 按线程维度管理 EventBus 实例的线程安全容器。
 *
 * 每个线程拥有独立的 EventBus，key 为线程 id；管理器只负责
 * 创建、查找、移除与统一销毁，不负责任何事件语义。
 *
 * @note 线程安全：所有 public 接口可被任意线程并发调用；
 *       但 EventBus 对象本身只应在其属主线程内使用
 *       （对象线程亲和性约束，跨线程投递请走投递队列）。
 */
class QESCORE_EXPORT EventBusManager
{
public:
    /**
     * @brief 获取管理器唯一实例。
     * @return 管理器指针，进程生命周期内有效，永不为 NULL。
     * @note 函数内静态对象，C++11 起初始化具备线程安全性。
     */
    static EventBusManager* getInstance();

public:
    /**
     * @brief 获取当前线程的 EventBus，不存在则创建。
     * @return 当前线程的 EventBus 指针，不为 NULL。
     */
    static EventBus* getCurrentEventBus();


    /**
     * @brief 指定"手动驱动"的线程
     *
     * 该线程的总线不自带驱动线程，必须由外部周期调用 processEvents()。
     * Qt 主线程必须在创建总线之前调用本函数，否则界面订阅会跑到
     * 总线的驱动线程里执行。
     *
     * @param threadId 手动驱动线程 id，传空 id 表示取消
     */
    static void setManualDriveThread(const std::thread::id& threadId);

    /// 判断指定线程是否为手动驱动（默认都不是）
    static bool isManualDriveThread(const std::thread::id& threadId);

    /// 主界面总线（手动驱动线程，QtEventBus）；GuiModule 用它绑定 GUI 线程
    /// @note 由 initApplication 保证已创建；取不到时退回当前线程总线
    static EventBus* mainThreadBus();

    /**
     * @brief 获取指定线程的 EventBus，不存在则创建。
     * @param threadId 目标线程 id。
     * @return 该线程的 EventBus 指针，不为 NULL。
     * @warning 若在 A 线程为 B 线程创建，会得到亲和性错误的后端对象，
     *          因此该重载只应由 threadId 对应线程自身调用。
     */
    EventBus* getEventBus(const std::thread::id& threadId);

    /**
     * @brief 查找指定线程的 EventBus，不创建。
     * @param threadId 目标线程 id。
     * @return 存在则返回指针，否则返回 NULL。
     */
    EventBus* findEventBus(const std::thread::id& threadId) const;

    /**
     * @brief 移除并销毁指定线程的 EventBus。
     * @param threadId 目标线程 id。
     * @return 移除成功返回 true，不存在返回 false。
     * @warning 应由该 EventBus 的属主线程调用，跨线程销毁后端对象
     *          会触发 Qt 的线程亲和性告警甚至崩溃。
     */
    bool removeEventBus(const std::thread::id& threadId);

    //////////////////////////////////////////////////////////////////////////
    // 具名执行线程：框架统一创建、登记、回收，插件不再自建线程
    //////////////////////////////////////////////////////////////////////////

    /**
     * @brief 具名线程登记项：名字、真实执行线程、总线、引用计数四者绑定
     *
     * 直接复用本管理器的 _buses / _mutex，不引入新的管理层；
     * threadId 恒等于 bus->threadId()，消除「_buses 的 key 是创建者线程、
     * affinity 却是隐藏驱动线程」造成的名实分离。
     */
    struct NamedThread
    {
        std::string     name;      ///< 线程名（进程级唯一，如 "net.io"）
        std::thread::id threadId;  ///< 真实执行线程 = bus->threadId()
        EventBus*       bus;       ///< 该线程的总线（不持有所有权）
        std::size_t     refCount;  ///< acquire/release 引用计数

        NamedThread() : bus(0), refCount(0) {}
    };

    /**
     * @brief 申请（或复用）一个具名执行线程，引用计数 +1
     * @param name 线程名；同名复用，不重复创建线程与总线
     * @return 登记项，threadId 即该总线真实的执行线程
     * @note 名字 -> 线程 -> 总线 -> Subscriber::affinity() 是同一条链路；
     *       驱动线程由框架启动并由 release() 回收，插件不得自行
     *       new std::thread / new QThread。
     */
    NamedThread acquire(const std::string& name);

    /**
     * @brief 归还具名线程，引用计数 -1；归零时停止并回收总线与驱动线程
     * @return 是否真正完成回收
     * @warning 调用前应先销毁该线程上的对象并 shutdown()，
     *          否则 closeWait() 会等一个已退出/仍在跑的驱动线程。
     */
    bool release(const std::string& name);

    //////////////////////////////////////////////////////////////////////////
    // 服务线程池：启动定大小，槽位懒建总线，服务轮询均分
    //////////////////////////////////////////////////////////////////////////

    /** @brief 初始化服务线程池大小（进程内只生效一次）
     *  @param size 槽位数；0=按硬件并发数推导；非0钳到 [2, 硬件并发数] */
    static void initThreadPool(std::size_t size);

    /// 当前线程池大小（未初始化时返回按硬件并发数推导的值）
    static std::size_t threadPoolSize();

    /** @brief 轮询取一个池内槽位（service.0 .. service.N-1）
     *  @note 首次命中才 acquire 创建总线与驱动线程（懒加载） */
    NamedThread acquireServiceThread();

    /// 归还槽位：引用计数归零才回收总线，name 须是 acquireServiceThread 返回值
    bool releaseServiceThread(const std::string& name);

    /**
     * @brief 当前已托管的 EventBus 数量。
     */
    std::size_t size() const;

    /**
     * @brief 获取全部已托管线程 id 的快照（升序）。
     */
    std::vector<std::thread::id> threadIds() const;

    /**
     * @brief 遍历全部 EventBus 的快照副本。
     * @param function 回调，签名 void(EventBus*)。
     * @note 快照在出锁后遍历，回调内可安全调用管理器的其它接口；
     *       但回调内不应销毁正在遍历的 EventBus。
     */
    template<typename Function>
    void forEachEventBus(Function function) const
    {
        std::vector<EventBus*> snapshot;
        {
            std::lock_guard<std::mutex> lock(_mutex);
            snapshot.reserve(_buses.size());
            for (typename std::map<std::thread::id, std::unique_ptr<EventBus> >::const_iterator
                     iter = _buses.begin(); iter != _buses.end(); ++iter) {
                snapshot.push_back(iter->second.get());
            }
        }
        for (typename std::vector<EventBus*>::iterator iter = snapshot.begin(); iter != snapshot.end(); ++iter) {
            function(*iter);
        }
    }

    /**
     * @brief 收集"全部线程总线"上的订阅者快照
     * @return 所有已登记订阅者的副本
     * @note 发布侧靠它找到跨线程订阅者：只查当前线程的总线会漏掉其它线程的对象。
     */
    std::vector<Subscriber*> allSubscribers() const;

    /// 内部 DispatchPlan 构建输入及拓扑版本。
    std::vector<std::shared_ptr<detail::SubscriberDispatchState> > allSubscriberStates() const;
    std::uint64_t subscriberGeneration() const;

    /**
     * @brief 全局派发事件（发布入口）
     *
     * 与线程无关：静态处理器在调用线程执行一次；同线程订阅者就地调用；
     * 其它线程的订阅者投递到其所属线程的总线队列。
     *
     * @param event  事件对象，共享所有权，跨线程任务会各自持有一份
     * @param filter 只派发给返回 true 的订阅者，传空表示广播
     * @return 同步执行部分的第一个非空返回值；跨线程结果不回传，需要时用 requestEvent()
     */
    AnyType dispatchEvent(std::shared_ptr<EventBase> event,
                          const SubscriberFilter &filter = SubscriberFilter());

    /**
     * @brief 直接派发：忽略订阅者归属线程，在当前线程就地执行全部 handler
     * @note 用于"非 GUI 线程同步调用 GUI 对象"等场景；调用方负责线程安全。
     *       不跨线程投递、不等待，目标线程无需正在驱动队列。
     * @return 第一个非空返回值
     */
    AnyType dispatchDirect(std::shared_ptr<EventBase> event,
                           const SubscriberFilter &filter = SubscriberFilter());

    /**
     * @brief 全局同步请求：派发并等待全部处理器执行完毕
     *
     * 同线程订阅者永远走就地调用分支，绝不会阻塞等待自己；
     * 跨线程处理器要求目标线程正在驱动自己的队列，否则只能等到超时。
     *
     * @param timeout   跨线程等待超时，<=0 表示无限等待
     * @param completed 可选输出：true 表示全部执行完毕，false 表示超时
     * @return 第一个非空返回值（同线程结果优先）
     */
    AnyType requestEvent(std::shared_ptr<EventBase> event,
                         std::chrono::milliseconds timeout,
                         bool *completed = 0,
                         const SubscriberFilter &filter = SubscriberFilter());
    ~EventBusManager();
private:

    EventBusManager();

    EventBusManager(const EventBusManager&) = delete;
    EventBusManager& operator=(const EventBusManager&) = delete;

private:
    static  EventBusManager s_instance;
    mutable std::mutex                                  _mutex;   ///< 保护 _buses 结构本身
    std::map<std::thread::id, std::unique_ptr<EventBus> > _buses; ///< <线程id, 该线程总线>
    std::map<std::string, NamedThread> _namedThreads; ///< <线程名, 具名线程登记项>
};



/**
 * @brief 创建总线实例
 * @param useQt true 使用 Qt 后端（QTimer/事件循环驱动，供 GUI 主线程）；
 *              false 使用纯 C++ 后端（自带驱动线程，供普通工作线程）
 * @return 新总线指针，调用方负责释放
 */
EventBus* createEventBus(bool useQt);

}

#endif // EVENTBUS_H
