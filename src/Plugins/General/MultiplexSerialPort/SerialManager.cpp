#include "SerialManager.h"
#include "SerialDataHandlerRegistry.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QThread>
#include <SerialWorker.h>
#include <QDebug>
#include <QApplication>
SerialManager::SerialManager(QObject *parent)
    : QObject(parent)
{
    // 串口数据到达后分发给插件注册的处理器（无人注册时无副作用）；
    // AutoConnection 把回调排队回本对象所属线程（通常是 GUI 线程）
    connect(this, &SerialManager::dataReceived, this,
            [](int ch, const QByteArray &data) {
                QES::serial::SerialDataHandlerRegistry::instance()->dispatch(ch, data);
            });

    // 【唯一线程】所有串口共用这一个线程
    m_workerThread = new QThread();
    connect(m_workerThread,&QThread::started,this,&SerialManager::createWorkers,Qt::ConnectionType::DirectConnection);


}

SerialManager::~SerialManager()
{
    if(m_workerThread)
    {
        m_workerThread->quit();
        m_workerThread->wait();
        m_workerThread->deleteLater();
        m_workerThread = nullptr;
    }

}

bool SerialManager::loadConfig(const QString &path)
{
    configPath = path;
    // 1. 打开文件
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "打开配置文件失败:" << path;
        return false;
    }

    // 2. 解析JSON
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qCritical() << "JSON解析错误:" << err.errorString();
        return false;
    }

    if (!doc.isObject()) {
        qCritical() << "配置文件根不是JSON对象";
        return false;
    }

    // 3. 获取channels数组
    QJsonObject root = doc.object();
    if (!root.contains("channels") || !root["channels"].isArray()) {
        qCritical() << "配置文件缺少 channels 数组";
        return false;
    }

    QJsonArray arr = root["channels"].toArray();
    m_configList.clear();

    // 4. 遍历每一路串口
    for (const QJsonValue& val : arr) {
        if (!val.isObject()) continue;

        QJsonObject obj = val.toObject();
        SerialConfig cfg;

        // 必选
        cfg.channelId = obj["id"].toInt();
        cfg.portName = obj["port"].toString();

        // 可选（带默认值）

        cfg.baudRate = obj["baudRate"].toInt(9600);
        cfg.dataBits = static_cast<QSerialPort::DataBits>(obj["dataBits"].toInt(8));
        cfg.parity = static_cast<QSerialPort::Parity>(obj["parity"].toInt(0));
        cfg.stopBits = static_cast<QSerialPort::StopBits>(obj["stopBits"].toInt(1));
        cfg.flow = static_cast<QSerialPort::FlowControl>(obj["flowControl"].toInt(0));
        cfg.enable = obj["enable"].toBool(true);


        m_configList.append(cfg);
    }

    qInfo() << "加载串口配置完成，共" << m_configList.size() << "路";
    return true;
}

bool SerialManager::loadConfig(const QList<SerialConfig>& configs)
{
    SystemConfigWidget();
    m_configList.clear();
    for (const auto& cfg : configs) {

        m_configList.append(cfg);
    }
    qInfo() << "从列表加载串口配置完成，共" << m_configList.size() << "路";
    return true;
}

bool SerialManager::saveConfig(const QString &path) const
{
    QJsonArray arr;
    for (const auto& cfg : m_configList) {
        QJsonObject obj;
        obj["id"]         = cfg.channelId;
        obj["port"]       = cfg.portName;
        obj["baudRate"]   = cfg.baudRate;
        obj["dataBits"]   = static_cast<int>(cfg.dataBits);
        obj["parity"]     = static_cast<int>(cfg.parity);
        obj["stopBits"]   = static_cast<int>(cfg.stopBits);
        obj["flowControl"] = static_cast<int>(cfg.flow);
        obj["enable"]     = cfg.enable;
        arr.append(obj);
    }

    QJsonObject root;
    root["channels"] = arr;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCritical() << "保存配置文件失败:" << path;
        return false;
    }

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();

    qInfo() << "串口配置已保存到:" << path << "共" << m_configList.size() << "路";
    return true;
}

void SerialManager::createWorkers()
{

    bool isAllOpen = true;
    for (auto cfg : m_configList) {
        if (m_workerMap.contains(cfg.channelId)) continue;


        if(!cfg.enable)
        {
            qWarning()<<"通道号:" <<cfg.channelId << " 未启用";
            continue;
        }
        if (cfg.channelId < 0 || cfg.portName.isEmpty()) {
            qWarning() << "无效通道配置，跳过 id:" << cfg.channelId;
            continue;
        }


        // 每个串口 = 1个worker
        SerialWorker* w = new SerialWorker(cfg.channelId, cfg);
        m_workerMap.insert(cfg.channelId, w);

        // 信号转发
        connect(w, &SerialWorker::dataReceived, this, &SerialManager::dataReceived,Qt::ConnectionType::DirectConnection);
        connect(w, &SerialWorker::errorOccurred, this, &SerialManager::errorOccurred,Qt::ConnectionType::DirectConnection);
        connect(w, &SerialWorker::opened, this, &SerialManager::channelOpened,Qt::ConnectionType::DirectConnection);
        connect(w,&SerialWorker::closed,this,&SerialManager::channelClosed,Qt::ConnectionType::DirectConnection);


        isAllOpen = isAllOpen &&  w->open();


    }

    serialLoaded(isAllOpen);
    if(isAllOpen)
    {
        saveConfig(configPath);
    }
    qInfo().noquote() << "串口共" << m_configList.size() << "路" << "启用了"<<m_workerMap.size() << "路";


}

bool SerialManager::startAll(const QString &path)
{
    if(!path.isEmpty())
    {
        loadConfig(path);
    }
    if(!m_workerThread->isRunning())
    {
        connect(qApp,&QApplication::aboutToQuit,this,&SerialManager::SystemConfigWidget,Qt::UniqueConnection);
        m_workerThread->start();
    }
    return true;
}

void SerialManager::SystemConfigWidget()
{
    for (auto w : m_workerMap.values()) {
       QMetaObject::invokeMethod(w, &SerialWorker::close, Qt::QueuedConnection);
    }
    m_workerThread->quit();

    // 3. 阻塞等待线程退出 (这是安全的，因为主事件循环即将停止)
    if (m_workerThread->wait()) {
          qDebug() << " 工作线程已安全退出。";
     } else {
          qDebug() << " 警告：线程退出超时！";
          // workerThread.terminate(); // 极端情况下使用
     }
//    this->disconnect();
    clearWorkers();
    workStop();
}

bool SerialManager::sendData(int channelId, const QByteArray &data)
{
    if (!m_workerMap.contains(channelId)) return false;
    auto w = m_workerMap[channelId];
    QMetaObject::invokeMethod(w, [=]() { w->sendData(data); }, Qt::QueuedConnection);
    return true;
}

QList<int> SerialManager::channelIds() const
{
    return  m_workerMap.keys();
}

bool SerialManager::isChannelOpen(int channelId) const
{
    if (!m_workerMap.contains(channelId)) return false;
    auto w = m_workerMap[channelId];
    if(w)
    {
        return  w->isOpen();
    }
    return false;
}

void SerialManager::clearWorkers()
{
    for (auto w : m_workerMap.values()) {
        delete  w;
    }
    m_workerMap.clear();
}
