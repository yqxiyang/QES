/**
 * @file    UdpConfigWidget.h
 * @brief   UDP 传输配置界面
 * @note    继承 INetworkConfigWidget，添加多播地址等 UDP 特有字段
 */
#ifndef UDPCONFIGWIDGET_H
#define UDPCONFIGWIDGET_H

#include "INetworkConfigWidget.h"

class QCheckBox;
namespace HPN {
/**
 * @brief UDP 配置界面
 * @note  在通用配置基础上增加：多播使能开关 + 多播组地址 + 多播源地址
 */
class HPN_EXPORT UdpConfigWidget : public INetworkConfigWidget
{
    Q_OBJECT
public:
    explicit UdpConfigWidget(QWidget* parent = nullptr);

    // INetworkConfigWidget interface
    TransportConfig getConfig() const override;
    void setConfig(const TransportConfig& cfg) override;
    QString transportType() const override { return UDP; }

    QWidget* createCustomSection(QWidget* parent) override;

private:
    QCheckBox*  m_multicastCheck = nullptr;
    QLineEdit*  m_multicastAddr = nullptr;
    QLineEdit*  m_multicastSource = nullptr;
};
}

#endif // UDPCONFIGWIDGET_H
