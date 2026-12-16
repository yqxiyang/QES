#ifndef TEST_H
#define TEST_H
#include <QObject>
#include <QESCore/Plugin.h>
#include <QESCore/MethodRegistry.h>
#include "QESCore/Module.h"
#include "HighPerformanceNetwork/INetworkTransport.h"

class Test :public QObject ,public QES::Module
{
    Q_OBJECT
public:
    Test();


    PB(netCreate,   QString, QString)

    PB(netStart,    QString, HPN::TransportConfig)


    ON(netDataReceived ,Test::dataReceived)
    //    PB(add,int,int)
    ON(setText,Test::setText)
    int add(int a, int b);
    void setText(const QString&txt);
    void dataReceived(const QString& txt, QByteArray data, QString ip, quint16 prot);
    // 订阅声明内嵌在类里，位置随意（可写在函数声明之前）；
    // 事件名由 Test::QesSubscribe_add::event() 提供，
    // 参数签名请在运行时用 FuncRegistry::findByName("add") 查 RouteKey
    ON(add, Test::add)

    PB(pp)

};

namespace Plugin2 {


class TEST2 :public QObject ,public QES::Module
{
    Q_OBJECT
public:


    int add(int a,int b);

    PB(sendData,int ,const QByteArray)

    ON(add, add)

    TEST2();
    ~TEST2(){ qDebug()<<Q_FUNC_INFO;}
};
}
#endif // TEST_H
