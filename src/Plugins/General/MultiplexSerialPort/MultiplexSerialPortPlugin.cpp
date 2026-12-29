#include "MultiplexSerialPortPlugin.h"
#include "MultiplexSerialPort.h"
#include "MultiplexSerialPortBridge.h"
#include "SerialConfig.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVariantMap>

#include <QESCore/RuntimeConfig.h>
MultiplexSerialPortPlugin::MultiplexSerialPortPlugin()
{

}

void MultiplexSerialPortPlugin::init()
{
    // configPath 参数：旧外部配置文件位置，缺失时从资源释放一份
    const QString path = configPath();
    if (!QFile::exists(path)) {
        QFile file(QStringLiteral(":/LowerPCSerailConfig.json"));
        const bool ok = file.copy(path);
        if (ok) {
            qDebug() << "串口配置文件拷贝成功：" << path;
            QFile f(path);
            f.setPermissions(QFile::ReadOwner | QFile::WriteOwner |
                             QFile::ReadGroup | QFile::WriteGroup |
                             QFile::ReadOther | QFile::WriteOther);
        } else {
            qDebug() << "串口配置文件拷贝失败：" << file.errorString();
        }
    }

    mp_bridge = new MultiplexSerialPortBridge(this);

    if (!autoStart()) {
        return;
    }

    MultiplexSerialPort::getInstance()->startAll(path);
}
