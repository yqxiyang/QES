#ifndef GENERICPLUGIN2_H
#define GENERICPLUGIN2_H
#include <QESCore/MethodRegistry.h>
#include <QESCore/Plugin.h>
#include "test.h"

#include <memory>

class GenericPlugin2 : public QES::Plugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IPlugin_iid FILE "Plugin2.json")

public:
    explicit GenericPlugin2(QObject *parent = nullptr);



    // IPlugin interface
public:
    void init() Q_DECL_OVERRIDE;
    bool isSupported() Q_DECL_OVERRIDE;
    bool closed() Q_DECL_OVERRIDE;

private:
    std::unique_ptr<Test> m_test; ///< 订阅者：总线由框架自动创建并驱动
    std::unique_ptr<Plugin2::TEST2> m_test2;
};

//REG(GenericPlugin2)

#endif // GENERICPLUGIN2_H
