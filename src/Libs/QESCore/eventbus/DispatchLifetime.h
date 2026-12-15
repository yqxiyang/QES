#ifndef DISPATCHLIFETIME_H
#define DISPATCHLIFETIME_H

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>

namespace QES {

struct HandlerBase;
class Subscriber;

namespace detail {

/// 等待调用前已经存在的派发纪元离开；之后进入的派发会看到 accepting=false。
void waitForDispatchQuiescence();

/**
 * @brief handler 本体与派发引之间的生命周期闸门
 *
 * DispatchPlan 和 queued task 只持有 HandlerSlot，不直接持有 handler 本体。
 * 退订时先关闭新租约，等待 accepts()/invoke() 排空，再析构 handler 本体。
 */
class HandlerSlot
{
public:
    class Lease
    {
    public:
        Lease() : m_slot(nullptr), m_handler(nullptr) {}

        Lease(Lease&& rhs) noexcept
            : m_slot(rhs.m_slot)
            , m_handler(rhs.m_handler)
        {
            rhs.m_slot = nullptr;
            rhs.m_handler = nullptr;
        }

        Lease& operator=(Lease&& rhs) noexcept
        {
            if (this != &rhs) {
                reset();
                m_slot = rhs.m_slot;
                m_handler = rhs.m_handler;
                rhs.m_slot = nullptr;
                rhs.m_handler = nullptr;
            }
            return *this;
        }

        ~Lease() { reset(); }

        HandlerBase* get() const { return m_handler; }
        HandlerBase* operator->() const { return m_handler; }
        explicit operator bool() const { return m_handler != nullptr; }

        void reset()
        {
            if (m_slot) {
                m_slot->release();
            }
            m_slot = nullptr;
            m_handler = nullptr;
        }

    private:
        Lease(HandlerSlot* slot, HandlerBase* handler)
            : m_slot(slot)
            , m_handler(handler)
        {
        }

        friend class HandlerSlot;

        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;

    private:
        HandlerSlot* m_slot;
        HandlerBase* m_handler;
    };

    explicit HandlerSlot(HandlerBase* handler)
        : m_handler(handler)
        , m_activeCalls(0)
        , m_accepting(true)
    {
    }

    // 关闭等待由 remove/clear 显式完成；旧计划在派发中析构时不能等待自身 epoch。
    ~HandlerSlot() = default;

    Lease acquire()
    {
        if (!m_accepting.load(std::memory_order_acquire)) {
            return Lease();
        }

        m_activeCalls.fetch_add(1, std::memory_order_relaxed);
        if (!m_accepting.load(std::memory_order_acquire) || !m_handler) {
            release();
            return Lease();
        }
        return Lease(this, m_handler.get());
    }

    /// 调用方必须持有 DispatchActivityLease；本体由 epoch 而非本 Lease 保护。
    HandlerBase* acquireDispatch()
    {
        if (!m_accepting.load(std::memory_order_acquire)) {
            return nullptr;
        }
        return m_handler.get();
    }

    void closeAndWait()
    {
        m_accepting.store(false, std::memory_order_release);
        waitForDispatchQuiescence();

        std::shared_ptr<HandlerBase> retired;
        {
            std::unique_lock<std::mutex> lock(m_mtx);
            m_cv.wait(lock, [this]() { return m_activeCalls.load(std::memory_order_relaxed) == 0; });
            retired = std::move(m_handler);
        }
        // handler 析构可能回调注册表，不能在 Slot 锁内执行。
    }

    bool owns(const HandlerBase* handler) const
    {
        std::lock_guard<std::mutex> lock(m_mtx);
        return m_handler.get() == handler;
    }

    bool isAccepting() const
    {
        return m_accepting.load(std::memory_order_acquire);
    }

private:
    void release()
    {
        if (m_activeCalls.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_cv.notify_all();
        }
    }

    HandlerSlot(const HandlerSlot&) = delete;
    HandlerSlot& operator=(const HandlerSlot&) = delete;

private:
    mutable std::mutex m_mtx;
    std::condition_variable m_cv;
    std::shared_ptr<HandlerBase> m_handler;
    std::atomic<std::size_t> m_activeCalls;
    std::atomic<bool> m_accepting;
};

/**
 * @brief Subscriber 原始指针的唯一安全入口
 *
 * Subscriber 由业务所有者销毁；派发侧只共享控制块。accepting=false 后，
 * 已进入的 activeCalls 会继续完成，新调用和已排队但未进入的调用统一丢弃。
 */
class SubscriberDispatchState
{
public:
    class Lease
    {
    public:
        Lease() : m_state(nullptr), m_subscriber(nullptr) {}

        Lease(Lease&& rhs) noexcept
            : m_state(rhs.m_state)
            , m_subscriber(rhs.m_subscriber)
        {
            rhs.m_state = nullptr;
            rhs.m_subscriber = nullptr;
        }

        Lease& operator=(Lease&& rhs) noexcept
        {
            if (this != &rhs) {
                reset();
                m_state = rhs.m_state;
                m_subscriber = rhs.m_subscriber;
                rhs.m_state = nullptr;
                rhs.m_subscriber = nullptr;
            }
            return *this;
        }

        ~Lease() { reset(); }

        Subscriber* get() const { return m_subscriber; }
        Subscriber* operator->() const { return m_subscriber; }
        explicit operator bool() const { return m_subscriber != nullptr; }

        void reset()
        {
            if (m_state) {
                m_state->release();
            }
            m_state = nullptr;
            m_subscriber = nullptr;
        }

    private:
        Lease(SubscriberDispatchState* state, Subscriber* subscriber)
            : m_state(state)
            , m_subscriber(subscriber)
        {
        }

        friend class SubscriberDispatchState;

        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;

    private:
        SubscriberDispatchState* m_state;
        Subscriber* m_subscriber;
    };

    explicit SubscriberDispatchState(Subscriber* subscriber)
        : m_identity(subscriber)
        , m_subscriber(subscriber)
        , m_activeCalls(0)
        , m_accepting(true)
    {
    }

    // Subscriber::shutdown()/析构已显式关闭；旧计划析构不得等待自身 epoch。
    ~SubscriberDispatchState() = default;

    Lease acquire()
    {
        if (!m_accepting.load(std::memory_order_acquire)) {
            return Lease();
        }

        m_activeCalls.fetch_add(1, std::memory_order_relaxed);
        if (!m_accepting.load(std::memory_order_acquire) || !m_subscriber) {
            release();
            return Lease();
        }
        return Lease(this, m_subscriber);
    }

    /// 调用方必须持有 DispatchActivityLease；对象由 epoch 而非本 Lease 保护。
    Subscriber* acquireDispatch()
    {
        if (!m_accepting.load(std::memory_order_acquire)) {
            return nullptr;
        }
        return m_subscriber;
    }

    void closeAndWait()
    {
        m_accepting.store(false, std::memory_order_release);
        waitForDispatchQuiescence();
        std::unique_lock<std::mutex> lock(m_mtx);
        m_cv.wait(lock, [this]() { return m_activeCalls.load(std::memory_order_relaxed) == 0; });
        m_subscriber = nullptr;
    }

    Subscriber* identity() const { return m_identity; }

    bool isAccepting() const
    {
        return m_accepting.load(std::memory_order_acquire);
    }

private:
    void release()
    {
        if (m_activeCalls.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_cv.notify_all();
        }
    }

    SubscriberDispatchState(const SubscriberDispatchState&) = delete;
    SubscriberDispatchState& operator=(const SubscriberDispatchState&) = delete;

private:
    Subscriber* const m_identity;
    mutable std::mutex m_mtx;
    std::condition_variable m_cv;
    Subscriber* m_subscriber;
    std::atomic<std::size_t> m_activeCalls;
    std::atomic<bool> m_accepting;
};

} // namespace detail
} // namespace QES

#endif // DISPATCHLIFETIME_H
