#include "CppEventBus.h"
using namespace QES;

CppEventBus::CppEventBus(bool autoDrive)
    : m_quit(false)
    , m_autoDrive(autoDrive)
    , m_ownerReady(false)
{
    if (m_autoDrive && !start()) {
        // 驱动线程起不来就退回手动模式，避免 threadId() 一直等不到驱动线程
        m_autoDrive = false;
    }
}

CppEventBus::~CppEventBus()
{
    quit();
    closeWait();
}

std::thread::id CppEventBus::threadId() const
{
    if (!m_autoDrive) {
        return m_threadId;  // 手动模式：由创建线程驱动
    }

    // 自动模式：等驱动线程报到，避免构造后立刻取到空 id
    std::unique_lock<std::mutex> lock(m_ownerMtx);
    m_ownerCv.wait(lock, [this]() { return m_ownerReady; });
    return m_owner;
}

void CppEventBus::run()
{
    {
        std::lock_guard<std::mutex> lock(m_ownerMtx);
        m_owner = std::this_thread::get_id();
        m_ownerReady = true;
    }
    m_ownerCv.notify_all();

    exec();
}

void CppEventBus::post(const Task &task)
{
    if (!task) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        m_tasks.push_back(task);
    }
    m_cv.notify_one();
}

int CppEventBus::processEvents()
{
    std::deque<Task> local;
    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        if (m_tasks.empty()) {
            return 0;
        }
        local.swap(m_tasks);
    }

    for (std::size_t i = 0; i < local.size(); ++i) {
        local[i]();
    }
    return static_cast<int>(local.size());
}

void CppEventBus::exec()
{
    while (true) {
        Task task;

        {
            std::unique_lock<std::mutex> lock(m_taskMtx);
            m_cv.wait(lock, [this]() { return m_quit || !m_tasks.empty(); });
            if (m_quit && m_tasks.empty()) {
                return;
            }
            task = m_tasks.front();
            m_tasks.pop_front();
        }

        task();
    }
}

void CppEventBus::quit()
{
    {
        std::lock_guard<std::mutex> lock(m_taskMtx);
        m_quit = true;
    }
    m_cv.notify_all();
}
