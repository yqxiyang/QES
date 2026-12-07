#include "MultiplexSerialPortPlugin.h"
#include "MultiplexSerialPort.h"
#include <QFile>
#include "MultiplexSerialPortBridge.h"
#define  SerailConfigPath "./LowerPCSerailConfig.json"
MultiplexSerialPortPlugin::MultiplexSerialPortPlugin()
{

}

void MultiplexSerialPortPlugin::init()
{
    if(!QFile::exists(SerailConfigPath))
    {
        QFile file(":/config/LowerPCSerailConfig.json");

        // 拷贝资源文件到外部路径
        bool ok = file.copy(SerailConfigPath);


        if (ok) {
            qDebug() << "串口配置文件拷贝成功：" << SerailConfigPath;
            QFile f(SerailConfigPath);
            f.setPermissions(   QFile::ReadOwner | QFile::WriteOwner |
                QFile::ReadGroup | QFile::WriteGroup |
                QFile::ReadOther | QFile::WriteOther);
        } else {
            qDebug() << "串口配置文件拷贝失败：" << file.errorString();
        }
    }

    mp_bridge = new MultiplexSerialPortBridge(this);
    MultiplexSerialPort::getInstance()->startAll(SerailConfigPath);


}
