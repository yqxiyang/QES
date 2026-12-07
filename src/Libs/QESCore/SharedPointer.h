#ifndef SHAREDPOINTER_H
#define SHAREDPOINTER_H

#include <atomic>
#include <type_traits>
#include <utility>
#include <functional>
namespace QES {


template <typename T>
class SharedPointer
{
    static_assert(std::is_class<T>::value,
        "SharedPointer<T>: T must be a class type");

private:
    T* m_ptr = nullptr;
    std::atomic<int>* m_ref = nullptr;

    // 构造私有：只有 Manager 能创建
    explicit SharedPointer(T* p = nullptr) : m_ptr(p) {
        if (m_ptr) {
            m_ref = new std::atomic<int>(1);
        }
    }

    // 引用计数 +1
    void add_ref() {
        if (m_ref) m_ref->fetch_add(1, std::memory_order_relaxed);
    }

    // 引用计数 -1，归 0 则释放资源
    void release() {
        if (!m_ref) return;
        if (m_ref->fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete m_ptr;      // 需要 T 声明 SharedPointer<T> 为 friend
            delete m_ref;
            m_ptr = nullptr;
            m_ref = nullptr;
        }
    }

    // 只有 Manager 能构造、能主动 release、能读 use_count
    friend class PluginManager;

public:
    // 拷贝构造
    SharedPointer(const SharedPointer& o)
        : m_ptr(o.m_ptr), m_ref(o.m_ref) {
        add_ref();
    }



    // 拷贝赋值
    SharedPointer& operator=(const SharedPointer& o) {
        if (this != &o) {
            release();
            m_ptr = o.m_ptr;
            m_ref = o.m_ref;
            add_ref();
        }
        return *this;
    }


    SharedPointer(SharedPointer&&) = default;
    SharedPointer& operator=(SharedPointer&&) = default;

    // 析构：减少引用计数
    ~SharedPointer() {
        release();
    }


    // 用户唯一能做的：使用对象
    T& operator*()  const { return *m_ptr; }
    T* operator->() const { return m_ptr; }
    explicit operator bool() const noexcept { return m_ptr != nullptr; }

    // 明确不提供：
    //   get()      —— 会外泄裸指针
    //   reset()    —— 会让用户触发释放
    //   release()  —— 同上
    //   swap()     —— 会绕开 Manager 的管理

private:
    // 只有 Manager 能看到（friend 权限）
    int use_count() const {
        return m_ref ? m_ref->load(std::memory_order_relaxed) : 0;
    }
};

} // namespace QES

#endif // SHAREDPOINTER_H
