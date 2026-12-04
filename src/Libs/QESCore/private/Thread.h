#ifndef QES_THREAD_H
#define QES_THREAD_H

#include <atomic>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
using NativeThreadHandle = HANDLE;
#elif __linux__ || __APPLE__
#include <pthread.h>
using NativeThreadHandle = pthread_t;
#endif

namespace QES {

/**
 * @brief 框架线程基类：start() 之后线程自己就会转起来
 *
 * 线程启动后的执行顺序：
 *   1. run()   —— 子类做线程内初始化（可选），比如构造订阅者；
 *   2. execBus() —— 基类自动进入事件循环，一直驱动本线程的总线队列，
 *                  直到 quit()。
 *
 * 也就是子类不需要自己写 while/processEvents：
 *
 *   class Worker : public QES::Thread {
 *   public:
 *       void run() override { m_sub.reset(new Sub); }   // 订阅者活在本线程
 *   private:
 *       std::unique_ptr<Sub> m_sub;
 *   };
 *
 *   Worker w;
 *   w.start();          // 自动跑起来
 *   w.closeWait();      // 请求退出并等待线程结束
 *
 * @note 若子类需要完全自己控制循环，可以不覆盖 run()，改为在 run() 里
 *       直接调用 execBus()/processBusEvents()，基类的自动 execBus()
 *       会在其返回后再接管一次，不会重复执行任务。
 */
class Thread
{
public:
    Thread();
    virtual ~Thread();

    bool start();
    bool isRunning();

    /// 请求退出（配合 execBus 使用），并等待线程结束
    void closeWait();

    /// 请求退出事件循环
    void quit();

    /// 线程内初始化：默认空实现，返回后基类自动进入事件循环
    virtual void run() {}

    /// 阻塞驱动本线程的总线队列，直到 quit()
    /// @note 由线程跳板自动调用；子类想自己控制循环时也可以在 run() 里调
    void execBus();

    /// 非阻塞处理一次队列，返回处理数量
    int processBusEvents();

protected:
    bool                _isRunning;
    NativeThreadHandle  _handle;
    std::atomic<bool>   _quit;
};

} // namespace QES

#endif // QES_THREAD_H
