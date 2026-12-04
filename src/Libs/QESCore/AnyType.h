#ifndef QESANYTYPE_H
#define QESANYTYPE_H

#include <typeinfo>
#include <type_traits>
#include <memory>
#include <string>
#include <utility>

namespace QES {


class AnyType
{
public:
    AnyType() = default;
    ~AnyType() = default;

    // 构造：接收任意T（统一 decay，避免 T 被推导成引用后与 const T& 重载冲突）
    // 约束掉 AnyType 自身：否则拷贝非 const 左值时，转发引用模板比拷贝构造更匹配，
    // 会把 AnyType 自己再包一层 Holder<AnyType>，取出来类型就变了
    template<typename T,
             typename std::enable_if<
                 !std::is_same<typename std::decay<T>::type, AnyType>::value, int>::type = 0>
    AnyType(const T& val)
        : m_impl(std::make_shared<Holder<typename std::decay<T>::type> >(val))
    {}

    // 移动构造（仅在 T 已绑定右值时才启用，避免真实类型被 const T& 抢走）
    template<typename T,
             typename std::enable_if<
                 !std::is_same<typename std::decay<T>::type, AnyType>::value, int>::type = 0>
    AnyType(T&& val)
        : m_impl(std::make_shared<Holder<typename std::decay<T>::type> >(std::forward<T>(val)))
    {}

    // 拷贝/移动
    AnyType(const AnyType& rhs) = default;
    AnyType(AnyType&& rhs) noexcept = default;
    AnyType& operator=(const AnyType& rhs) = default;
    AnyType& operator=(AnyType&& rhs) noexcept = default;

    bool isEmpty() const
    {
        return !m_impl;
    }

    // 判断是不是目标类型
    template<typename T>
    bool is() const
    {
        return m_impl && m_impl->typeId() == typeid(T);
    }

    // 取值，失败抛异常
    template<typename T>
    T get() const
    {
        if (!is<T>())
        {
            throw std::bad_cast();
        }
        return static_cast<Holder<T>*>(m_impl.get())->data;
    }

    // 取值，带默认值，不抛异常
    template<typename T>
    T getOr(const T& def) const
    {
        if (!is<T>())
            return def;
        return static_cast<Holder<T>*>(m_impl.get())->data;
    }

    // 清空
    void reset()
    {
        m_impl.reset();
    }

private:
    // 基类
    struct BaseHolder
    {
        virtual ~BaseHolder() = default;
        virtual const std::type_info& typeId() const = 0;
    };

    // 模板持有类
    template<typename T>
    struct Holder : BaseHolder
    {
        explicit Holder(const T& v) : data(v) {}
        explicit Holder(T&& v) : data(std::forward<T>(v)) {}

        const std::type_info& typeId() const override
        {
            return typeid(T);
        }
        T data;
    };

    std::shared_ptr<BaseHolder> m_impl;
};
}

#ifndef QES__ANYTYPE
#define QES__ANYTYPE
#endif

#endif // QESANYTYPE_H
