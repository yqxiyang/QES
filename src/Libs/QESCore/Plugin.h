#pragma once
#ifndef PLUGIN_H
#define PLUGIN_H

#include <QGenericPlugin>
#include "QESCore_global.h"
#include <QDebug>
#include "ClassRegistry.h"
#define IPlugin_iid "com.example.IndustrialControl.IPlugin/1.0"
namespace QES {

class  IPlugin
{
public:
    virtual ~IPlugin() = default;
    /**
        * @brief start 启动插件
        * @param pluginName 宿主注入的插件名（json name），依赖与资源归属都用它
        * @param metaJson   宿主注入的插件元数据
        * @note 由 Plugin 模板实现：先记录名字与元数据，再调用派生类 init()，
        *       因此插件无需（也不能）自己维护这两个值
        */
    virtual void start(const QString& pluginName, const QJsonObject& metaJson) = 0;
    /**
        * @brief isSupported 检查插件是否能够被加载
        * @abstract 如果这个函数返回false  将不会执行init 也不会加载该插件内容
        * @return
        */
    virtual bool isSupported()= 0;
    /**
        * @brief closed 插件析构前调用
        * @return
        */
    virtual bool closed() =0;


    //  宿主通过这个虚函数拿到类信息
    virtual const std::vector<fwdetail::Entry>& classInfo() = 0;


    //       friend class SharedPointer<IPlugin>;
};












class QESCORE_EXPORT Plugin :public QObject, public IPlugin {
    Q_OBJECT

public:
    Plugin(QObject * parent = nullptr);
    virtual ~Plugin();


    QString plginName();

    QJsonObject metaJson();


    const std::vector<fwdetail::Entry> &classInfo() override;
    bool isSupported()  override ;
    bool closed()  override ;
    void start(const QString& pluginName, const QJsonObject& metaJson)  final override ;


// IPlugin interface
protected:
    virtual void init() = 0  ;

private:
    fwdetail::ClassRegistry* m_registry;
    QString m_plginName ;
    QJsonObject m_metaJson;


};





} // namespace QES




Q_DECLARE_INTERFACE(QES::Plugin, IPlugin_iid)
#endif // PLUGIN_H
