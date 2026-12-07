#ifndef CLASSREGISTRY_H
#define CLASSREGISTRY_H


#include "QESCore_global.h"
#include "Reflection.h"
#include "TypeInfo.h"
#include <mutex>
#include <string>
#include <vector>
namespace QES {
namespace fwdetail {






    // 类型工厂
    typedef void* (*CreateFunc)();

    // 静态注册描述符
    // 只保存静态字符串、函数指针和链表指针
    struct TypeDescriptor
    {
        const char* name;
        CreateFunc create;
        TypeDescriptor* next;
        const TypeInfo* info; ///< 该类型的静态特征与来源位置（由 REG 宏生成）

        TypeDescriptor(
        const char* n,
        CreateFunc f,
        const TypeInfo* i = nullptr)
        : name(n)
        , create(f)
        , next(nullptr)
        , info(i)
        {
        }
    };

    // 最终对外提供的注册信息
    struct Entry
    {
        std::string name;
        CreateFunc create;

        // 反射信息（finalize 时从 TypeInfo 拷入，仍是纯值，跨 DLL 安全）
        std::string key;          ///< typeid(T).name()
        std::string file;
        int         line;
        std::size_t size;
        bool        isModule;
        bool        isPolymorphic;
        bool        isAbstract;

        Entry();
    };

    // 每个插件独立拥有一份 ClassRegistry
    class QESCORE_EXPORT ClassRegistry
    {
    public:
        ClassRegistry();

        ~ClassRegistry();

        ClassRegistry(const ClassRegistry&) = delete;
        ClassRegistry& operator=(const ClassRegistry&) = delete;

        // 添加类信息描述符
        void add(TypeDescriptor* descriptor);


        // 完成注册表构建
        void finalize();

        // 获取注册信息
        const std::vector<Entry>& entries() const;

        std::string name() const;
        void setName(const std::string &name);

    private:

        TypeDescriptor* m_head;

        std::vector<Entry> m_entries;
        std::string m_name;
        bool m_finalized;
    };

    // 注册描述符到当前加载上下文
    QESCORE_EXPORT void registerDescriptor(
        TypeDescriptor* descriptor);

    // 获取当前加载上下文
    QESCORE_EXPORT ClassRegistry*  currentRegistry();

    // 设置当前加载上下文，返回旧值
    QESCORE_EXPORT ClassRegistry* exchangeCurrentRegistry(
        ClassRegistry* registry);

    // RAII 加载上下文
    class  QESCORE_EXPORT  RegistryScope
    {
    public:

        explicit RegistryScope(ClassRegistry* registry);

        ~RegistryScope();

    private:

        ClassRegistry* m_previous;
    };



} // namespace fwdetail
} // namespace QES
// =====================================================
// 注册宏
//// 注册时只能将其写到 实现的文件中 请勿写在会被包含的头文件中
// =====================================================

#define QES_REG_CONCAT2(a, b) a##b
#define QES_REG_CONCAT(a, b) QES_REG_CONCAT2(a, b)

#define QES_REG_IMPL(TYPE, N)                              \
    namespace {                                            \
        static void* QES_REG_CONCAT(_qes_create_, N)()    \
        {                                                  \
            return new TYPE();                             \
        }                                                  \
                                                           \
        /* 类型特征：REG 时自动生成，实现方不需要额外操作 */ \
        static QES::fwdetail::TypeInfo                     \
            QES_REG_CONCAT(_qes_typeinfo_, N) =            \
                QES::fwdetail::makeTypeInfo<TYPE>(         \
                    #TYPE, __FILE__, __LINE__);            \
                                                           \
        static QES::fwdetail::TypeDescriptor              \
            QES_REG_CONCAT(_qes_descriptor_, N)(           \
                #TYPE,                                     \
                &QES_REG_CONCAT(_qes_create_, N),          \
                &QES_REG_CONCAT(_qes_typeinfo_, N));       \
                                                           \
        struct QES_REG_CONCAT(_qes_registrar_, N)          \
        {                                                  \
            QES_REG_CONCAT(_qes_registrar_, N)()           \
            {                                              \
                QES::fwdetail::registerDescriptor(         \
                    &QES_REG_CONCAT(_qes_descriptor_, N)); \
            }                                              \
        };                                                 \
                                                           \
        static  QES_REG_CONCAT(_qes_registrar_, N)          \
            QES_REG_CONCAT(_qes_registrar_instance_, N);   \
    }
#ifndef REG
#define REG(TYPE) QES_REG_IMPL(TYPE, __COUNTER__)
#endif// REG
#endif // CLASSREGISTRY_H
