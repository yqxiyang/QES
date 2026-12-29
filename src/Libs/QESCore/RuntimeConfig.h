#ifndef QES_RUNTIME_CONFIG_H
#define QES_RUNTIME_CONFIG_H

#include "QESCore_global.h"

#include <QJsonObject>
#include <QSet>
#include <QString>

class QObject;

namespace QES {

/**
 * @brief 运行时配置（应用目录下的 QESRuntime.json）
 *
 * 配置格式：
 * @code
 * {
 *     "ui": true,                              // 界面总开关，false 时不加载 requiresUi 插件
 *     "style": "black",                        // 启动皮肤
 *     "threadPoolSize": 0,                     // 服务线程池大小，0=硬件并发数-1
 *     "plugins": {                             // 每个插件：启用开关 + 启动参数合一
 *         "UiFramework": { "enable": true },   // enable 缺省默认 true
 *         "LogPlugin":   { "enable": true, "params": [ { ... } ] }  // 参数列表统一用 params
 *     }
 * }
 * @endcode
 *
 * 规则：
 *   - 配置文件不存在：全部启用；
 *   - JSON 无效：load() 返回 false，同时保持全部启用（不让配置问题阻断启动）；
 *   - 插件节点为对象时读 enable 判启用；为 bool 时兼容旧格式（false 表示禁用）；
 *   - 插件启动参数统一由框架经 metaObject() 管理：读配置后按属性名
 *     setProperty() 注入，退出时收集属性回写；插件只需声明
 *     Q_PROPERTY(<类型> <名字> READ ... WRITE ...)，参数键统一用 params；
 *   - 复合/自定义类型：特化 QES::ParamFormat<T> 并用
 *     QES_REGISTER_PARAM_FORMAT(T) 静态登记，框架按属性类型名查表调用；
 *     未登记的类型走 QJsonValue 与 QVariant 的内置直通转换；
 *   - 被禁用的插件若被其他插件 depends 引用，依赖方在依赖解析时一并跳过。
 *   - 安全例外：PermissionPlugin 不允许通过 enable=false 关闭（权限管理是框架
 *     安全边界），配置禁用时仍强制加载；唯一跳过权限加载的方式是在顶层
 *     permissionBypassToken 填写与数据库加密解锁串一致的明文，该串仅管理员
 *     可在权限管理界面生成/轮换/吊销。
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

    /// 服务线程池大小（threadPoolSize 字段，0/缺失=硬件并发数-1）
    int threadPoolSize() const;

    /// 全局数据库配置（顶层 database 节点，字段与 Storage::DBConfig 同名：
    /// driver/host/port/database/username/password/options）；未配置返回空对象
    QJsonObject databaseConfig() const;

    /// 权限解锁串（顶层 permissionBypassToken 节点，默认空）：
    /// 与数据库首次初始化写入的加密解锁串一致时，本次启动跳过权限加载
    QString permissionBypassToken() const;
    /// 写回/清除顶层权限解锁串（空串表示清除）；同步更新内存缓存
    bool setPermissionBypassToken(const QString& token);

    /// 读取某插件启动参数（plugins.<name> 整个对象，含 enable）；未配置返回空对象
    QJsonObject pluginArgs(const QString& pluginName) const;

    /// 确保插件配置节点存在：已存在返回 false（调用方直接用 pluginArgs() 读取），
    /// 不存在则用 defaults 建 { "enable": true, ...defaults } 写回配置文件，返回 true
    bool ensurePluginArgs(const QString& pluginName, const QJsonObject& defaults);

    /// 从 QObject 收集可持久化属性为 JSON：派生类 Q_PROPERTY(isStored/isReadable/isWritable)
    /// + 动态属性；不支持的 QVariant 类型跳过
    QJsonObject collectPluginArgs(const QObject* plugin) const;

    /// 读取：把 plugins.<name> 除 enable 外的键通过 setProperty() 注入 QObject
    void applyPluginArgs(QObject* plugin, const QString& pluginName) const;

    /// 回写：收集 QObject 当前属性，合并进 plugins.<name>（保留 enable 与未知键），写回文件
    void savePluginArgs(QObject* plugin, const QString& pluginName);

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

    QJsonObject readConfigRoot() const;                          ///< 读文件为根对象，失败返回空
    bool writeConfigRoot(const QJsonObject& root);               ///< 覆盖写回文件
    bool writePluginNode(const QString& name, const QJsonObject& node); ///< 读-合并-写单个插件节点

    bool m_uiEnabled;
    QString m_styleFile;
    int m_threadPoolSize;
    QJsonObject m_database;
    QString m_permissionBypassToken;
    QJsonObject m_plugins;
    QSet<QString> m_disabledPlugins;
};

} // namespace QES

#endif // QES_RUNTIME_CONFIG_H
