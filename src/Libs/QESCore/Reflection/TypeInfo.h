#ifndef QES_REFLECTION_TYPEINFO_H
#define QES_REFLECTION_TYPEINFO_H

#include <cstddef>
#include <cstdio>
#include <string>
#include <type_traits>
#include <typeinfo>

#include "Module.h"

namespace QES {
namespace fwdetail {

/**
 * @brief 一个类型的静态特征与来源信息
 *
 * 全部是值类型（string/size_t/bool），拷贝进 QESCore 后与插件 DLL 的生命周期无关，
 * 因此跨 DLL 查询安全。
 *
 * @note key 统一用 typeid(T).name()：BusEventRegistry 也是这个口径，
 *       所以"类的类型信息"与"类的事件契约"能按同一把钥匙 join。
 */
struct TypeInfo
{
    std::string key;         ///< typeid(T).name()，进程内唯一键
    std::string displayName; ///< 宏里写的类名文本，如 "Widget"
    std::string file;        ///< 登记位置
    int         line;        ///< 登记行号
    std::size_t size;        ///< sizeof(T)
    bool        isModule;    ///< 是否继承 QES::Module（即"实现方只继承 Module"也能被看见）
    bool        isPolymorphic;
    bool        isAbstract;

    TypeInfo()
        : line(0)
        , size(0)
        , isModule(false)
        , isPolymorphic(false)
        , isAbstract(false)
    {
    }

    /// 便于日志输出（inline：REG 在插件 TU 里实例化，不依赖 QESCore 的导出符号）
    std::string toString() const
    {
        std::string text = displayName;
        text += " key=";
        text += key;
        text += " size=";

        char number[64];
        std::snprintf(number, sizeof(number), "%d", static_cast<int>(size));
        text += number;

        text += isModule ? " module" : " plain";
        if (isPolymorphic) {
            text += " polymorphic";
        }
        if (isAbstract) {
            text += " abstract";
        }
        text += " @";
        text += file;
        text += ":";

        std::snprintf(number, sizeof(number), "%d", line);
        text += number;
        return text;
    }
};

/**
 * @brief 由模板在编译期生成一份 TypeInfo
 *
 * @param displayName 宏传入 #T
 * @param file        宏传入 __FILE__
 * @param line        宏传入 __LINE__
 */
template <typename T>
TypeInfo makeTypeInfo(const char* displayName, const char* file, int line)
{
    TypeInfo info;
    info.key           = typeid(T).name();
    info.displayName   = displayName ? displayName : "";
    info.file          = file ? file : "";
    info.line          = line;
    info.size          = sizeof(T);
    info.isModule      = std::is_base_of<QES::Module, T>::value;
    info.isPolymorphic = std::is_polymorphic<T>::value;
    info.isAbstract    = std::is_abstract<T>::value;
    return info;
}

/**
 * @brief 从 "MyWidget::onData" 这样的成员名文本里取出类名
 * @return 没有 "::" 时返回空串（此时由调用方退回 typeid 名）
 */
inline std::string classNameFromMethodText(const char* methodText)
{
    if (!methodText) {
        return std::string();
    }

    const std::string text(methodText);
    const std::string::size_type pos = text.rfind("::");
    if (pos == std::string::npos) {
        return std::string();
    }
    return text.substr(0, pos);
}

/**
 * @brief 只登记类型特征，展示名退回 typeid 名（PB 宏用）
 */
template <typename T>
TypeInfo makeTypeInfoForClass(const char* file, int line)
{
    TypeInfo info = makeTypeInfo<T>("", file, line);
    info.displayName = typeid(T).name();
    return info;
}

/**
 * @brief 由成员名文本推导类型信息（ON 宏用）
 *
 * ON(demo, MyWidget::onDemo) 里的 #method 天然带着类名文本，
 * 因此即使实现方只写 ON、不写 REG，也能得到可读的类型名。
 */
template <typename T>
TypeInfo makeTypeInfoFromMethodText(const char* methodText, const char* file, int line)
{
    TypeInfo info = makeTypeInfo<T>("", file, line);

    const std::string className = classNameFromMethodText(methodText);
    info.displayName = className.empty() ? std::string(typeid(T).name()) : className;
    return info;
}

} // namespace fwdetail
} // namespace QES

#endif // QES_REFLECTION_TYPEINFO_H
