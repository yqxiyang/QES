/**
 * @file    TcpClientConfigWidget.cpp
 * @brief   TCP Client 配置界面实现
 */
#include "TcpClientConfigWidget.h"
#include "NetworkManager.h"
#include <QGroupBox>
#include <QFormLayout>
namespace HPN {
// 自动注册
static struct TcpClientCfgRegistrar {
    TcpClientCfgRegistrar() {
        NetworkManager::instance()->registerConfigWidgetFactory(
            TCPClient, [](QWidget* p) { return new TcpClientConfigWidget(p); });
    }
} _autoTcpCliCfgReg;

TcpClientConfigWidget::TcpClientConfigWidget(QWidget* parent)
    : INetworkConfigWidget(parent)
{
    // TCP Client 不需要本地端口（系统自动分配）...但保留可配置
    // 加载自定义区域
    if (m_customLayout && m_customLayout->count() == 0) {
        auto* custom = createCustomSection(this);
        if (custom) {
            m_customLayout->addWidget(custom);
        }
    }
}

QWidget* TcpClientConfigWidget::createCustomSection(QWidget* parent)
{
    auto* group = new QGroupBox(tr("TCP Client 配置"), parent);
    auto* form = new QFormLayout(group);

    m_autoReconnectCheck = new QCheckBox(tr("启用自动重连"), group);
    m_autoReconnectCheck->setChecked(true);
    QObject::connect(m_autoReconnectCheck, &QCheckBox::toggled,
                     this, &TcpClientConfigWidget::configChanged);
    form->addRow(m_autoReconnectCheck);

    m_reconnectIntervalSpin = new QSpinBox(group);
    m_reconnectIntervalSpin->setRange(1000, 60000);
    m_reconnectIntervalSpin->setValue(3000);
    m_reconnectIntervalSpin->setSuffix(" ms");
    m_reconnectIntervalSpin->setSingleStep(1000);
    m_reconnectIntervalSpin->setMinimumWidth(140);
    QObject::connect(m_reconnectIntervalSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &TcpClientConfigWidget::configChanged);
    form->addRow(tr("重连间隔:"), m_reconnectIntervalSpin);

    QObject::connect(m_autoReconnectCheck, &QCheckBox::toggled,
                     m_reconnectIntervalSpin, &QSpinBox::setEnabled);

    return group;
}

TransportConfig TcpClientConfigWidget::getConfig() const
{
    TransportConfig cfg;
    cfg.transportType = QStringLiteral("TCP_Client");
    cfg.localAddress  = m_localAddressCombo->currentData().toString();
    cfg.localPort     = static_cast<quint16>(m_localPortSpin->value());
    cfg.remoteAddress = m_remoteAddressEdit->text().trimmed();
    cfg.remotePort    = static_cast<quint16>(m_remotePortSpin->value());
    cfg.recvBufferSize = m_recvBufferSpin->value() * 1024;
    cfg.sendBufferSize = m_sendBufferSpin->value() * 1024;

    cfg.extra["autoReconnect"]    = m_autoReconnectCheck->isChecked();
    cfg.extra["reconnectInterval"] = m_reconnectIntervalSpin->value();
    return cfg;
}

void TcpClientConfigWidget::setConfig(const TransportConfig& cfg)
{
    int idx = m_localAddressCombo->findData(cfg.localAddress);
    if (idx >= 0) {
        m_localAddressCombo->setCurrentIndex(idx);
    }
    m_localPortSpin->setValue(cfg.localPort);
    m_remoteAddressEdit->setText(cfg.remoteAddress);
    m_remotePortSpin->setValue(cfg.remotePort);
    m_recvBufferSpin->setValue(cfg.recvBufferSize / 1024);
    m_sendBufferSpin->setValue(cfg.sendBufferSize / 1024);

    if (m_autoReconnectCheck) {
        m_autoReconnectCheck->setChecked(cfg.extra.value("autoReconnect", true).toBool());
    }
    if (m_reconnectIntervalSpin) {
        m_reconnectIntervalSpin->setValue(cfg.extra.value("reconnectInterval", 3000).toInt());
    }
}
}
