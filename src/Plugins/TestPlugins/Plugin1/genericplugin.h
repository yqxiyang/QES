#ifndef GENERICPLUGIN_H
#define GENERICPLUGIN_H

#include <QGenericPlugin>
#include <QESCore/Plugin.h>
#include <QESCore/ClassRegistry.h>
#include <QESCore/MethodRegistry.h>
class GenericPlugin : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "Plugin1.json")
//    QES_EVENT(created, QString)
public:
    explicit GenericPlugin(QObject *parent = nullptr);


    // IPlugin interface
public:
    void init() Q_DECL_OVERRIDE;
    bool isSupported() Q_DECL_OVERRIDE;
    bool closed() Q_DECL_OVERRIDE;
};


class Q_DECL_EXPORT  Test
{
public:

    Test()
    {
        qDebug()<<Q_FUNC_INFO;
    }

    virtual ~Test();

};
REG(Test)


namespace Plugin1 {

class TEST2 :public QObject ,public QES::Module
{
    Q_OBJECT


public:

    ON(add, TEST2::add)

    int add(int a,int b);




    TEST2();
    ~TEST2();
};
}
#endif // GENERICPLUG;IN_H
