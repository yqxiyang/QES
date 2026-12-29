#ifndef QES_SERIAL_DATA_HANDLER_REGISTRY_H
#define QES_SERIAL_DATA_HANDLER_REGISTRY_H

#include <QtCore/qglobal.h>

#if defined(MULTIPLEXSERIALPORT_LIBRARY)
#  define SERIALREGISTRY_EXPORT Q_DECL_EXPORT
#else
#  define SERIALREGISTRY_EXPORT Q_DECL_IMPORT
#endif

#include <QByteArray>
#include <QList>
#include <QReadWriteLock>
#include <QString>
#include <functional>

namespace QES {
namespace serial {

/// 串口数据处理器：收到某通道数据时回调（channelId 为通道号）
using SerialDataHandler = std::function<void(int channelId, const QByteArray& data)>;

/**
 * @brief 串口数据处理器描述（多路串口插件扩展点）
 *
 * 其它插件可注册自己的数据处理器，无需修改 SerialManager/SerialWorker：
 *   QES::serial::SerialDataHandlerDesc d;
 *   d.id = "MyPlugin.parser";
 *   d.handler = [](int ch, const QByteArray& data) { ... };
 *   QES::serial::SerialDataHandlerRegistry::instance()->registerHandler(d, ownerName());
 * 卸载时调用 removeByOwner(ownerName()) 回收。
 */
struct SERIALREGISTRY_EXPORT SerialDataHandlerDesc
{
    QString           id;          ///< 唯一 id，建议 "插件名.用途"
    QString           description; ///< 说明文本
    SerialDataHandler handler;     ///< 数据回调

    SerialDataHandlerDesc();
};

/**
 * @brief 串口数据处理器注册表（按 owner 归属回收）
 *
 * 无注册时 SerialManager 行为保持不变；dispatch() 在锁外调用各处理器，
 * 处理器内可安全访问注册表。
 */
class SERIALREGISTRY_EXPORT SerialDataHandlerRegistry
{
public:
    static SerialDataHandlerRegistry* instance();

    /// 注册处理器；id 为空、handler 为空或 id 重复返回 false
    bool registerHandler(const SerialDataHandlerDesc& desc, const QString& owner);
    /// 按 id 注销
    bool unregisterHandler(const QString& id);
    /// 注销某个插件的全部处理器，返回注销数量
    int  removeByOwner(const QString& owner);
    /// 已注册处理器（按注册顺序）
    QList<SerialDataHandlerDesc> handlers() const;
    bool contains(const QString& id) const;
    /// 把收到的数据分发给所有已注册处理器
    void dispatch(int channelId, const QByteArray& data);

private:
    struct Entry
    {
        SerialDataHandlerDesc desc;
        QString               owner;
    };

    SerialDataHandlerRegistry();
    ~SerialDataHandlerRegistry() = default;

    mutable QReadWriteLock m_lock;
    QList<Entry>           m_entries;
};

} // namespace serial
} // namespace QES

#endif // QES_SERIAL_DATA_HANDLER_REGISTRY_H
