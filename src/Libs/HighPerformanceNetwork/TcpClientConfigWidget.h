/**
 * @file    TcpClientConfigWidget.h
 * @brief   TCP Client 配置界面
 */
#ifndef TCPCLIENTCONFIGWIDGET_H
#define TCPCLIENTCONFIGWIDGET_H

#include "INetworkConfigWidget.h"

#include <QCheckBox>
namespace HPN {
class HPN_EXPORT TcpClientConfigWidget : public INetworkConfigWidget
{
    Q_OBJECT
public:
    explicit TcpClientConfigWidget(QWidget* parent = nullptr);

    TransportConfig getConfig() const override;
    void setConfig(const TransportConfig& cfg) override;
    QString transportType() const override { return TCPClient; }

    QWidget* createCustomSection(QWidget* parent) override;

private:
    QCheckBox* m_autoReconnectCheck = nullptr;
    QSpinBox*  m_reconnectIntervalSpin = nullptr;
};
}
#endif // TCPCLIENTCONFIGWIDGET_H
