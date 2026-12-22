#ifndef QES_EVENTSTATISTIC_H
#define QES_EVENTSTATISTIC_H

#include <atomic>
#include <cstddef>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "QESCore_global.h"

namespace QES {

/**
 * @brief 单个事件的运行统计
 */
struct QESCORE_EXPORT EventStat
{
    std::size_t posted;     ///< 发布次数（dispatchEvent / requestEvent 入口）
    std::size_t dispatched; ///< 实际调用处理器的次数
    std::size_t failed;     ///< 处理器抛异常的次数
    std::size_t dropped;    ///< 丢弃次数（无处理器 / 订阅者失效 / 无总线）
    double      maxMicros;  ///< 单次处理器调用的最长耗时（微秒）

    EventStat();
};

/**
 * @brief 事件运行统计表
 *
 * 只做计数与耗时统计，不参与派发决策；用于回答"事件到底通没通、慢不慢"。
 * 与 BusEventRegistry（声明清单）互补：那张表说"声明了什么"，
 * 这张表说"运行时发生了多少次"。
 *
 * @note 线程安全。跨 DLL 通过 QESCore 导出的 instance() 访问同一份表。
 */
class QESCORE_EXPORT EventStatistic
{
public:
    /// 全局唯一实例
    static EventStatistic* instance();

    /// 统计总开关：关闭后所有 record* 变为空操作（默认开启，保持原有诊断功能）
    /// 高频发布场景可关闭，省去热路径上的计时、字符串构造与加锁查表。
    static bool enabled() { return s_enabled.load(std::memory_order_relaxed); }
    static void setEnabled(bool value) { s_enabled.store(value, std::memory_order_relaxed); }

    /// 记录一次发布
    void recordPosted(const std::string& eventName);

    /// 记录一次成功派发（micros 为本次调用耗时）
    void recordDispatched(const std::string& eventName, double micros);

    /// 记录一次处理器异常
    void recordFailed(const std::string& eventName);

    /// 记录一次丢弃
    void recordDropped(const std::string& eventName);

    /// 取单个事件的统计（不存在时返回全 0）
    EventStat get(const std::string& eventName) const;

    /// 全部统计（按事件名升序）
    std::vector<std::pair<std::string, EventStat> > all() const;

    /// 一行一条的可读摘要，便于写日志
    std::string summary() const;

    /// 清空统计
    void reset();

private:
    EventStatistic() {}
    ~EventStatistic() {}

    EventStatistic(const EventStatistic&);
    EventStatistic& operator=(const EventStatistic&);

    EventStat& slot(const std::string& eventName);

    static std::atomic<bool>         s_enabled;
    mutable std::mutex             m_mtx;
    std::map<std::string, EventStat> m_stats;
};

} // namespace QES

#endif // QES_EVENTSTATISTIC_H
