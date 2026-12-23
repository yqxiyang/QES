#ifndef QES_PARAM_FORMAT_H
#define QES_PARAM_FORMAT_H

#include "QESCore_global.h"
#include "QES_PP.h"

#include <QHash>
#include <QJsonValue>
#include <QMetaType>
#include <QPair>
#include <QString>
#include <QVariant>
#include <functional>

namespace QES {

/**
 * @brief 插件启动参数的"类型格式"扩展点
 *
 * 框架统一用 metaObject() 管理插件的 Q_PROPERTY：读配置 -> 按属性名注入、
 * 退出时收集属性 -> 写回配置。Qt 内置类型（int / QString / QVariantMap ...）
 * 由 QJsonValue 与 QVariant 直通；复合/自定义类型只需特化本模板并实现
 * toJson / fromJson，再用 QES_REGISTER_PARAM_FORMAT 静态登记：
 *
 * @code
 * using EndpointMap = QMap<QString, HPN::TransportConfig>;
 * namespace QES {
 * template <> struct ParamFormat<EndpointMap> {
 *     static QJsonValue  toJson(const EndpointMap& v);
 *     static EndpointMap fromJson(const QJsonValue& v);
 * };
 * }
 * QES_REGISTER_PARAM_FORMAT(EndpointMap)
 * @endcode
 *
 * 注册宏在 DLL 静态初始化期按属性类型名登记 format，并同时完成
 * qRegisterMetaType<T>(#T)（Qt5 的 QMetaProperty::read/write 要求类型名
 * 已注册）；框架运行时按 QMetaProperty::typeName() 查表调用。
 * 开发者只需规定属性类型，复合类型实现 ParamFormat<T> 特化即可。
 */
template <typename T>
struct ParamFormat
{
    static QJsonValue toJson(const T& v)
    {
        return QJsonValue::fromVariant(QVariant::fromValue(v));
    }
    static T fromJson(const QJsonValue& v)
    {
        return qvariant_cast<T>(v.toVariant());
    }
};

/**
 * @brief 属性类型名 -> 格式器 的注册表（进程生命周期单例）
 */
class QESCORE_EXPORT ParamFormatRegistry
{
public:
    using ToJsonFn   = std::function<QJsonValue(const QVariant&)>;
    using FromJsonFn = std::function<QVariant(const QJsonValue&)>;

    static ParamFormatRegistry* instance();

    /// 以属性类型名登记某个 T 的 ParamFormat<T>（由注册宏调用）
    template <typename T>
    bool registerFormat(const char* typeName)
    {
        return registerFormat(QString::fromLatin1(typeName),
            [](const QVariant& v) { return ParamFormat<T>::toJson(qvariant_cast<T>(v)); },
            [](const QJsonValue& j) -> QVariant {
                return QVariant::fromValue(ParamFormat<T>::fromJson(j));
            });
    }

    bool      hasFormat(const QString& typeName) const;
    QJsonValue toJson(const QString& typeName, const QVariant& v) const;
    QVariant  fromJson(const QString& typeName, const QJsonValue& j) const;

private:
    ParamFormatRegistry();
    bool registerFormat(const QString& typeName, const ToJsonFn& to, const FromJsonFn& from);

    QHash<QString, QPair<ToJsonFn, FromJsonFn>> m_formats;
};

} // namespace QES

/**
 * @brief 静态登记一个属性类型的格式器（放在插件 .cpp 内）
 * @note 类型名取 #Type，必须与 Q_PROPERTY 中写的类型名一致；
 *       含逗号的类型请先用 using 起别名再传给本宏；
 *       自定义类型仍需 Q_DECLARE_METATYPE(Type) 提供 QMetaTypeId 特化。
 */
#define QES_REGISTER_PARAM_FORMAT(Type)                                        \
    namespace {                                                               \
    static const int QES_PP_CAT(qes_param_metatype_registered_, __COUNTER__) =  \
        qRegisterMetaType<Type>(#Type);                                      \
    static const bool QES_PP_CAT(qes_param_format_registered_, __COUNTER__) =   \
        QES::ParamFormatRegistry::instance()->registerFormat<Type>(#Type);     \
    }

#endif // QES_PARAM_FORMAT_H
