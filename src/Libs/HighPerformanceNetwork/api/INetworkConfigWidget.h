/**
 * @file    INetworkConfigWidget.h
 * @brief   网络传输配置界面抽象基类
 */
#ifndef INETWORKCONFIGWIDGET_H
#define INETWORKCONFIGWIDGET_H

#include "HighPerformanceNetwork_global.h"
#include "INetworkTransport.h"
#include <QWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QFormLayout>
#include <QVBoxLayout>
namespace HPN {
class HPN_EXPORT INetworkConfigWidget : public QWidget
{
    Q_OBJECT
public:
    explicit INetworkConfigWidget(QWidget* parent = nullptr);
    virtual ~INetworkConfigWidget();

    virtual TransportConfig getConfig() const = 0;
    virtual void setConfig(const TransportConfig& cfg) = 0;
    virtual QString transportType() const = 0;
    virtual QWidget* createCustomSection(QWidget* parent);
    virtual void hideRemote();

signals:
    void configChanged();

protected:
    void buildDefaultUi();

    QComboBox*  m_localAddressCombo = nullptr;
    QSpinBox*   m_localPortSpin = nullptr;
    QLineEdit*  m_remoteAddressEdit = nullptr;
    QSpinBox*   m_remotePortSpin = nullptr;
    QSpinBox*   m_recvBufferSpin = nullptr;
    QSpinBox*   m_sendBufferSpin = nullptr;
    QVBoxLayout* m_customLayout = nullptr;

private:
    QFormLayout* formLayout ;
};
}
#endif // INETWORKCONFIGWIDGET_H
