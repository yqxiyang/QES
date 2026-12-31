#ifndef QES_REFLECTION_REFLECTION_H
#define QES_REFLECTION_REFLECTION_H

#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

#include "QESCore_global.h"
#include "TypeInfo.h"

namespace QES {
namespace fwdetail {

/**
 * @brief 进程级类型反射索引
 *
 * 数据来源全部是"实现方已经在做的事"，不需要额外宏：
 *   1. REG(T)  —— 注册时自动登记类型特征；
 *   2. class X : public QES::Module —— 出现在反射表中（由 REG 或事件登记带入）。
 *
 * 与插件级 ClassRegistry 的关系：ClassRegistry 管"本插件有哪些类 + 怎么造"，
 * 这里管"整个进程有哪些类型 + 它们的静态特征"，两者互不替代。
 *
 * @note 线程安全。跨 DLL 通过 QESCore 导出的 instance() 访问同一份索引。
 */
class QESCORE_EXPORT Reflection
{
public:
    /// 全局唯一实例，进程生命周期有效
    static Reflection* instance();

    /// 登记一条类型信息；key 相同的重复登记会被忽略
    void add(const TypeInfo& info);

    /// 按 typeid 键查询
    bool find(const std::string& key, TypeInfo* out) const;

    /// 按人类可读名查询（如 "Widget"）
    bool findByName(const std::string& displayName, TypeInfo* out) const;

    /**
     * @brief 按源码类名或 typeid 键查询：先匹配 displayName，再匹配 key
     *
     * QES_CLASS(ClassName) 登记的展示名即 #ClassName，因此优先按类名命中；
     * 未写 QES_CLASS 的类型仍可通过 typeid 键查询。
     */
    bool findClass(const std::string& nameOrKey, TypeInfo* out) const;

    /// 全部登记（按登记顺序）
    std::vector<TypeInfo> all() const;

    /**
     * @brief 该类在总线上的事件契约（订阅/发布），如 "sub dataChanged(...)"
     *
     * 数据来自 BusEventRegistry：ON / PB 宏登记事件时已经把类名写了进去，
     * 所以这里不需要实现方额外声明任何东西。
     *
     * @param key typeid(T).name()，即 TypeInfo::key
     */
    std::vector<std::string> eventsOf(const std::string& key) const;

    /**
     * @brief 该类注册到 FuncRegistry 的处理器，形如 "demo(签名)"
     *
     * 数据来自 ON 注册时生成的 MethodHelper，其 classKey() 就是所属类的
     * typeid 名，因此同样不需要实现方额外声明。
     */
    std::vector<std::string> handlersOf(const std::string& key) const;

    /// 登记条数
    std::size_t size() const;

    /// 一行一条的可读摘要，便于写日志
    std::string summary() const;

    /// 清空（仅退出 / 单元测试）
    void clear();

private:
    Reflection() {}
    ~Reflection() {}

    Reflection(const Reflection&);
    Reflection& operator=(const Reflection&);

    mutable std::mutex        m_mtx;
    std::vector<TypeInfo>     m_items;
};

} // namespace fwdetail
} // namespace QES

#endif // QES_REFLECTION_REFLECTION_H
