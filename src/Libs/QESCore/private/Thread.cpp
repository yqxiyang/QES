#include "Thread.h"
#include "../EventBus.h"
#include "../EventBusManager.h"

#include <chrono>
#include <thread>

namespace QES {

// 静态跳板函数
#ifdef _WIN32
static unsigned __stdcall threadEntry(void* arg)
{
    Thread* pThis = reinterpret_cast<Thread*>(arg);
    pThis->run();      // 线程内初始化
    pThis->execBus();  // 自动驱动本线程总线队列，直到 quit()
    return 0;
}
#else
static void* threadEntry(void* arg)
{
    Thread* pThis = reinterpret_cast<Thread*>(arg);
    pThis->run();
    pThis->execBus();
    return nullptr;
}
#endif

Thread::Thread()
    : _isRunning(false)
    , _quit(false)
#ifdef _WIN32
    , _handle(nullptr)
#else
    , _handle(0)
#endif
{
}

Thread::~Thread()
{
    closeWait();
}

bool Thread::start()
{
    if (_isRunning)
        return false;

    _quit.store(false);

#ifdef _WIN32
    _handle = reinterpret_cast<HANDLE>(_beginthreadex(
        nullptr,
        0,
        threadEntry,
        this,
        0,
        nullptr
        ));
    if (_handle == nullptr)
        return false;
#else
    int ret = pthread_create(&_handle, nullptr, threadEntry, this);
    if (ret != 0)
        return false;
#endif

    _isRunning = true;
    return true;
}

bool Thread::isRunning()
{
    return _isRunning;
}

void Thread::quit()
{
    _quit.store(true);
}

void Thread::execBus()
{
    EventBus* bus = EventBusManager::getCurrentEventBus();

    // 1ms 轮询：没有事件时让出 CPU，有事件时延迟可忽略
    while (!_quit.load()) {
        bus->processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

int Thread::processBusEvents()
{
    return EventBusManager::getCurrentEventBus()->processEvents();
}

void Thread::closeWait()
{
    if (!_isRunning)
        return;

    // 先请求退出，否则 run() 里的 execBus() 会一直阻塞，join 等不到头
    quit();

#ifdef _WIN32
    WaitForSingleObject(_handle, INFINITE);
    CloseHandle(_handle);
    _handle = nullptr;
#else
    pthread_join(_handle, nullptr);
#endif
    _isRunning = false;
}

} // namespace QES
