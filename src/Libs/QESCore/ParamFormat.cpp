#include "ParamFormat.h"

namespace QES {

ParamFormatRegistry* ParamFormatRegistry::instance()
{
    // 进程生命周期单例：插件 DLL 的静态注册器早于宿主启动，退出阶段仍需可用
    static ParamFormatRegistry* s_instance = new ParamFormatRegistry();
    return s_instance;
}

ParamFormatRegistry::ParamFormatRegistry() {}

bool ParamFormatRegistry::registerFormat(const QString& typeName,
                                         const ToJsonFn& to,
                                         const FromJsonFn& from)
{
    if (typeName.isEmpty() || !to || !from) {
        return false;
    }
    m_formats.insert(typeName, qMakePair(to, from));
    return true;
}

bool ParamFormatRegistry::hasFormat(const QString& typeName) const
{
    return m_formats.contains(typeName);
}

QJsonValue ParamFormatRegistry::toJson(const QString& typeName, const QVariant& v) const
{
    const auto it = m_formats.constFind(typeName);
    return (it != m_formats.constEnd()) ? it.value().first(v)
                                        : QJsonValue::fromVariant(v);
}

QVariant ParamFormatRegistry::fromJson(const QString& typeName, const QJsonValue& j) const
{
    const auto it = m_formats.constFind(typeName);
    return (it != m_formats.constEnd()) ? it.value().second(j) : j.toVariant();
}

} // namespace QES
