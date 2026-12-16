#ifndef QES_RUNTIME_CONFIG_H
#define QES_RUNTIME_CONFIG_H

#include "QESCore_global.h"

#include <QJsonObject>
#include <QSet>
#include <QString>

namespace QES {

/**
 * @brief 运行时配置（应用目录下的 QESRuntime.json）
 *
 * 用于在启动前裁剪插件集合，配置格式：
 * @code
 * {
 *     "ui": true,                       // 界面总开关，false 时不加载 requiresUi 插件
 *     "plugins": { "UiDemo": false }    // 按 json name 单独禁用插件；未配置默认启用
 * }
 * @endcode
 *
 * 规则：
 *   - 配置文件不存在：全部启用；
 *   - JSON 无效：load() 返回 false，同时保持全部启用（不让配置问题阻断启动）；
 *   - 被禁用的插件若被其他插件 depends 引用，依赖方在依赖解析时一并跳过。
 */
class QESCORE_EXPORT RuntimeConfig
{
public:
    static RuntimeConfig* getInstance();

    /**
     * @brief 运行根目录（bin）
     *
     * 约定：可执行文件位于 bin/<平台>/<配置>/（如 bin/win/debug），
     * 而样式等与操作系统无关的资源放在 bin 下，由本函数回退两级得到。
     * 不符合该结构时退回可执行文件所在目录。
     */
    static QString runtimeRoot();

    /// 运行配置文件路径：<bin>/QESRuntime.json
    static QString configFilePath();

    /// 载入配置；文件不存在时恢复默认并返回 true，JSON 无效返回 false（仍保持默认全开）
    bool load(const QString& filePath);

    /// 界面总开关（ui 字段，默认 true）
    bool uiEnabled() const;

    /// 启动皮肤 id（style 字段，对应 <bin>/style/<id> 目录），默认 black；"none" 表示不套样式
    QString styleFile() const;

    /**
     * @brief isPluginEnabled 判断插件是否允许加载
     * @param name     插件 json name
     * @param metaData 插件 json 元数据（读取 requiresUi）
     */
    bool isPluginEnabled(const QString& name, const QJsonObject& metaData) const;

private:
    RuntimeConfig();
    RuntimeConfig(const RuntimeConfig&);
    RuntimeConfig& operator=(const RuntimeConfig&);

    bool m_uiEnabled;
    QString m_styleFile;
    QSet<QString> m_disabledPlugins;
};

} // namespace QES

#endif // QES_RUNTIME_CONFIG_H
