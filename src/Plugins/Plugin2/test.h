#ifndef TEST_H
#define TEST_H
#include <QObject>
#include <QESCore/Plugin.h>
#include <QESCore/MethodRegistry.h>
#include "QESCore/Module.h"


class Test :public QObject ,public QES::Module
{
    Q_OBJECT
public:
    Test();

    //    PB(add,int,int)

    int add(int a, int b);
    void setText(const QString&txt);

    // 订阅声明内嵌在类里：其他插件可通过 Test::QesSubscribe_add::args 看到参数表
    ON(add, add)
    ON(setText,setText)
};


class TEST2 :public QObject ,public QES::Module
{
    Q_OBJECT
public:


    int add(int a,int b);


    ON(add, add)

    TEST2();
    ~TEST2(){ qDebug()<<Q_FUNC_INFO;}
};

#endif // TEST_H
