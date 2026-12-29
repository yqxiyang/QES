#ifndef QSSFILEMONITOR_H
#define QSSFILEMONITOR_H

#include "QESCore_global.h"

#include "Module.h"
#include "MethodRegistry.h"
#include "StyleCatalog.h"

#include <QFileSystemWatcher>
#include <QJsonObject>
#include <QString>
#include <QStringList>

/**
 * @brief QSS 换肤管理器
 *
 * 皮肤目录约定（一个皮肤 = 一个目录，三部分自齐）：
 * @code
 * <bin>/style/<皮肤id>/
 *     <皮肤id>.json      描述信息（中文名、说明、指定样式文件）
 *     qss/*.css          样式文件（也允许用 css/ 或直接放在皮肤目录下）
 *     image/*.png        该皮肤自己的资源，样式里用 url(./style/<皮肤id>/image/xxx.png) 引用
 *                       注意：QSS 由 setStyleSheet(QString) 从字符串加载，Qt 把 url() 相对
 *                       进程工作目录（= <bin>/）解析，不是相对样式文件所在目录
 * @endcode
 *
 * json 字段：
 * @code
 * {
 *     "name": "black",              // 可选，与目录名一致
 *     "displayName": "暗夜蓝",       // 界面显示名称（缺省回落 name/目录名）
 *     "description": "深色主题",     // 可选，菜单项提示
 *     "author": "QES",              // 可选
 *     "version": "1.0",             // 可选
 *     "style": "styleBlack.css"     // 可选，qss 下的样式文件名；缺省取目录内第一个
 * }
 * @endcode
 *
 * 对上层只暴露事件接口，任何插件（含工作线程）发一个事件即可换肤：
 *
 *   ON（命令）：
 *     - qssSwitch(QString style)  切换皮肤，参数为皮肤 id（目录名），
 *                                 传 "none" 表示恢复 Qt 默认样式；
 *     - qssReload()               重新加载当前皮肤文件（手工触发热更新）。
 *
 *   PB（通知）：
 *     - qssChanged(QString style) 切换成功，参数为皮肤 id；
 *     - qssError(QString message) 切换失败（皮肤不存在/内容为空等）。
 *
 * 当前皮肤 id 记录在 <bin>/QESRuntime.json 的 style 字段，下次启动自动应用。
 *
 * @note 事件处理器运行在 GUI 线程（主线程总线由 QTimer 驱动），
 *       因此 qApp->setStyleSheet 一定在界面线程执行。
 */
class QESCORE_EXPORT QssFileMonitor : public QFileSystemWatcher,
                                      public QES::Module,
                                      public QES::StyleCatalog
{
    Q_OBJECT
    QES_CLASS(QssFileMonitor)

    ON(qssSwitch, onQssSwitch)
    ON(qssReload, onQssReload)

    ON(qssSetStyleDir , setStyleDirectory)

    PB(qssChanged, QString)
    PB(qssError, QString)

public:
    explicit QssFileMonitor(QObject* parent = nullptr);
    ~QssFileMonitor() Q_DECL_OVERRIDE;

    /// 当前实例（Application 创建时登记），供界面插件读取皮肤列表
    static QssFileMonitor* instance();

    /// 皮肤根目录，默认 <bin>/style
    void setStyleDirectory(const QString& dir);
    QString styleDirectory() const;

    /// 全部可用皮肤 id（目录名，按名称升序）
    QStringList availableStyles() const;

    /// 皮肤显示名称：json 的 displayName，缺省回落 name，再回落 id
    QString styleDisplayName(const QString& styleId) const;

    /// 皮肤说明：json 的 description，缺省为空
    QString styleDescription(const QString& styleId) const;

    /// 当前皮肤 id；未应用样式时为空
    QString currentStyle() const;

    /**
     * @brief 应用皮肤
     * @param styleId  皮肤 id（目录名），"none" 表示清除样式
     * @param persist  true 时把 id 写回 QESRuntime.json
     * @return 成功返回 true
     */
    bool applyStyle(const QString& styleId, bool persist = true);

    /// 按 QESRuntime.json 的 style 字段应用皮肤（启动时调用）
    bool applyStyleFromConfig();

    /// 清除样式，回到 Qt 默认外观
    void clearStyle(bool persist = true);

    /// 重新加载当前皮肤文件
    void reload();

    /// 停止接收事件并断开文件监听；由所有者在本对象析构前调用
    void shutdownMonitor();

signals:
    /// Qt 侧通知（非事件总线订阅者用）
    void styleChanged(const QString& styleId);

    /// 可用皮肤列表变化（style 下新增/删除皮肤目录）
    void stylesAvailableChanged();

private:
    void onFileChanged(const QString& path);
    void onDirectoryChanged(const QString& path);
    void onQssSwitch(const QString& styleId);
    void onQssReload();

    bool applyFromFile(const QString& path, bool persist, const QString& styleId);
//    bool writeStyleToConfig(const QString& styleId);
    QString skinCssPath(const QString& styleId) const;
    QJsonObject skinMeta(const QString& styleId) const;
    void reportError(const QString& message);

    QString m_styleDir;      ///< 皮肤根目录
    QString m_configPath;    ///< QESRuntime.json 路径
    QString m_currentStyle;  ///< 当前皮肤 id
    QString m_currentPath;   ///< 当前皮肤样式的绝对路径
    QStringList m_watchedFiles;
    bool    m_shutdown;
};

#endif // QSSFILEMONITOR_H
