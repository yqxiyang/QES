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
        * @brief init 初始化插件
        */
    virtual void start() = 0;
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


    virtual void setMetaJson(const QJsonObject &json) = 0;


    virtual void setPluginName(const QString &name) = 0;


    //  宿主通过这两个虚函数拿到类信息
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
    void start()  final override ;


// IPlugin interface
protected:
    virtual void init() = 0  ;

private:

    void setMetaJson(const QJsonObject &json) Q_DECL_FINAL Q_DECL_OVERRIDE;
    void setPluginName(const QString &name) Q_DECL_FINAL Q_DECL_OVERRIDE;

    fwdetail::ClassRegistry* m_registry;
    QString m_plginName ;
    QJsonObject m_metaJson;


};





} // namespace QES




Q_DECLARE_INTERFACE(QES::Plugin, IPlugin_iid)
#endif // PLUGIN_H
