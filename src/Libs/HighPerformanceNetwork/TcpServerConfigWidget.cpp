/**
 * @file    TcpServerConfigWidget.cpp
 * @brief   TCP Server 配置界面实现
 */
#include "TcpServerConfigWidget.h"
#include "NetworkManager.h"
#include <QGroupBox>
#include <QFormLayout>
namespace HPN {
// 自动注册
static struct TcpServerCfgRegistrar {
    TcpServerCfgRegistrar() {
        NetworkManager::instance()->registerConfigWidgetFactory(
            TCPServer, [](QWidget* p) { return new TcpServerConfigWidget(p); });
    }
} _autoTcpSrvCfgReg;

TcpServerConfigWidget::TcpServerConfigWidget(QWidget* parent)
    : INetworkConfigWidget(parent)
{
    // 禁用远端地址字段（Server 不需要）
//    m_remoteAddressEdit->setVisible(false);
//    m_remotePortSpin->setVisible(false);

    // 隐藏表单中的远端行
    hideRemote();

    // 加载自定义区域
    if (m_customLayout && m_customLayout->count() == 0) {
        auto* custom = createCustomSection(this);
        if (custom) {
            m_customLayout->addWidget(custom);
        }
    }
}

QWidget* TcpServerConfigWidget::createCustomSection(QWidget* parent)
{
    auto* group = new QGroupBox(tr("TCP Server 配置"), parent);
    auto* form = new QFormLayout(group);

    m_maxConnectionsSpin = new QSpinBox(group);
    m_maxConnectionsSpin->setRange(1, 10000);
    m_maxConnectionsSpin->setValue(100);
    m_maxConnectionsSpin->setMinimumWidth(140);
    QObject::connect(m_maxConnectionsSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &TcpServerConfigWidget::configChanged);
    form->addRow(tr("最大连接数:"), m_maxConnectionsSpin);

    return group;
}

TransportConfig TcpServerConfigWidget::getConfig() const
{
    TransportConfig cfg;
    cfg.transportType = QStringLiteral("TCP_Server");
    cfg.localAddress  = m_localAddressCombo->currentData().toString();
    cfg.localPort     = static_cast<quint16>(m_localPortSpin->value());
    cfg.recvBufferSize = m_recvBufferSpin->value() * 1024;
    cfg.sendBufferSize = m_sendBufferSpin->value() * 1024;

    cfg.extra["maxConnections"] = m_maxConnectionsSpin->value();
    return cfg;
}

void TcpServerConfigWidget::setConfig(const TransportConfig& cfg)
{
    int idx = m_localAddressCombo->findData(cfg.localAddress);
    if (idx >= 0) {
        m_localAddressCombo->setCurrentIndex(idx);
    }
    m_localPortSpin->setValue(cfg.localPort);
    m_recvBufferSpin->setValue(cfg.recvBufferSize / 1024);
    m_sendBufferSpin->setValue(cfg.sendBufferSize / 1024);

    if (m_maxConnectionsSpin) {
        m_maxConnectionsSpin->setValue(cfg.extra.value("maxConnections", 100).toInt());
    }
}
}
