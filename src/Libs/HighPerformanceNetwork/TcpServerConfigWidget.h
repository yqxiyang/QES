/**
 * @file    TcpServerConfigWidget.h
 * @brief   TCP Server 配置界面
 */
#ifndef TCPSERVERCONFIGWIDGET_H
#define TCPSERVERCONFIGWIDGET_H

#include "INetworkConfigWidget.h"

#include <QSpinBox>
namespace HPN {
class HPN_EXPORT TcpServerConfigWidget : public INetworkConfigWidget
{
    Q_OBJECT
public:
    explicit TcpServerConfigWidget(QWidget* parent = nullptr);

    TransportConfig getConfig() const override;
    void setConfig(const TransportConfig& cfg) override;
    QString transportType() const override { return TCPServer; }

    QWidget* createCustomSection(QWidget* parent) override;

private:
    QSpinBox* m_maxConnectionsSpin = nullptr;
};
}

#endif // TCPSERVERCONFIGWIDGET_H
