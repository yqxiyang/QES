#ifndef QES_BUSEVENT_H
#define QES_BUSEVENT_H

#include <cstddef>
#include <mutex>
#include <string>
#include <typeinfo>
#include <vector>

#include "QESCore_global.h"
#include "FunctionTraits.h"
#include "RouteKey.h"

namespace QES {

/**
 * @brief 总线事件方向
 */
enum BusEventDirection
{
    BusEventSubscribe = 0, ///< 订阅（由 ON 宏登记）
    BusEventPublish   = 1  ///< 发布（由 PB 宏登记，本期尚未启用）
};

/**
 * @brief 一条"总线事件"登记信息
 *
 * 只保存字符串：类名、事件名、参数签名、方向、登记位置。
 * 跨 DLL 传的是字符串而不是类型，所以插件与宿主之间可以安全比对。
 */
struct QESCORE_EXPORT BusEventInfo
{
    std::string       className; ///< typeid(ClassType).name()
    std::string       eventName; ///< 事件名，如 "dataChanged"
    std::string       signature; ///< typeid(tuple<decay 后参数...>).name()
    BusEventDirection direction; ///< 订阅 / 发布
    std::string       file;      ///< 声明所在文件
    int               line;      ///< 声明所在行

    BusEventInfo();
    BusEventInfo(const std::string& cls,
                 const std::string& event,
                 const std::string& sig,
                 BusEventDirection dir,
                 const char* filePath,
                 int lineNumber);

    /// 同一条登记（类名 + 事件名 + 签名 + 方向）相等
    bool operator==(const BusEventInfo& rhs) const;

    /// 便于日志输出，如：[sub] Widget::onDataChanged event=dataChanged sig=...
    std::string toString() const;
};

/**
 * @brief 总线事件登记表
 *
 * ON 宏在静态初始化期把"某类订阅了某事件"写进来，形成一张可查询的事件清单。
 * 与 FuncRegistry 的区别：FuncRegistry 管"事件 -> 处理器"的路由；
 * 这里管"谁声明了哪些事件"的清单，用于自检、日志与后续的构件连线。
 *
 * @note 线程安全：所有接口可被任意线程并发调用。
 *       跨 DLL 时始终通过 QESCore 导出的 instance() 访问同一份表。
 */
class QESCORE_EXPORT BusEventRegistry
{
public:
    /// 全局唯一实例（函数内静态，进程生命周期有效，永不为 NULL）
    static BusEventRegistry* instance();

    /// 登记一条总线事件；完全重复的登记会被忽略
    void add(const BusEventInfo& info);

    /// 全部登记（按登记顺序）
    std::vector<BusEventInfo> all() const;

    /// 指定类的全部登记
    std::vector<BusEventInfo> ofClass(const std::string& className) const;

    /// 指定事件名上的订阅方登记
    std::vector<BusEventInfo> subscribersOf(const std::string& eventName) const;

    /**
     * @brief 签名自检：同名事件上"发布签名"与"订阅签名"不一致的说明
     *
     * 两侧都有登记且签名集合不同才算冲突；只有单侧登记（还没人发 / 还没人收）
     * 不算冲突。返回空表示全部对得上。
     */
    std::vector<std::string> checkSignatures() const;

    /// 把全部登记与自检结果写进日志：正常条目用 LOGD，冲突用 LOGW
    void logSummary() const;

    /// 全部事件名（去重，按登记顺序）
    std::vector<std::string> eventNames() const;

    /// 登记条数
    std::size_t size() const;

    /// 清空（仅供进程退出 / 单元测试）
    void clear();

private:
    BusEventRegistry() {}
    ~BusEventRegistry() {}

    BusEventRegistry(const BusEventRegistry&);
    BusEventRegistry& operator=(const BusEventRegistry&);

    mutable std::mutex        m_mtx;
    std::vector<BusEventInfo> m_items;
};

/**
 * @brief 由成员函数指针类型生成登记信息
 *
 * 必须在"完整类上下文"（例如宏生成的静态成员函数体）里调用，
 * 且成员函数地址须显式限定为 &ClassName::method（由 QES_CLASS 提供
 * QesSelfClass），以兼容 GCC / Clang 的 ISO C++ 检查。
 *
 * @param method    成员函数指针（仅用于类型推导，不会被调用）
 * @param eventName 事件名
 * @param direction 订阅 / 发布
 * @param filePath  声明所在文件（宏传 __FILE__）
 * @param line      声明所在行（宏传 __LINE__）
 */
template <typename Method>
BusEventInfo makeBusEvent(Method method,
                          const char* eventName,
                          BusEventDirection direction,
                          const char* filePath,
                          int line)
{
    (void)method;

    typedef typename FunctionTraits<Method>::ClassType ClassType;
    typedef typename FunctionTraits<Method>::ArgsTuple ArgTuple;
    typedef typename DecayTuple<ArgTuple>::type      DecayedArgs;

    return BusEventInfo(typeid(ClassType).name(),
                        eventName,
                        typeid(DecayedArgs).name(),
                        direction,
                        filePath,
                        line);
}

} // namespace QES

#endif // QES_BUSEVENT_H
