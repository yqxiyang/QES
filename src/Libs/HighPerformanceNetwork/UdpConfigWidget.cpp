/**
 * @file    UdpConfigWidget.cpp
 * @brief   UDP 传输配置界面实现
 */
#include "UdpConfigWidget.h"
#include "NetworkManager.h"
#include <QCheckBox>
#include <QGroupBox>
#include <QFormLayout>
#include <QLabel>
namespace HPN {
// 自动注册配置界面工厂
static struct UdpConfigWidgetRegistrar {
    UdpConfigWidgetRegistrar() {
        NetworkManager::instance()->registerConfigWidgetFactory(
            UDP, [](QWidget* p) { return new UdpConfigWidget(p); });
    }
} _autoUdpCfgReg;

UdpConfigWidget::UdpConfigWidget(QWidget* parent)
    : INetworkConfigWidget(parent)
{
    // 如果构造时自定义区域尚未创建，手动触发
    if (m_customLayout && m_customLayout->count() == 0) {
        auto* custom = createCustomSection(this);
        if (custom) {
            m_customLayout->addWidget(custom);
        }
    }
}

QWidget* UdpConfigWidget::createCustomSection(QWidget* parent)
{
    auto* group = new QGroupBox(tr("UDP 多播配置"), parent);
    auto* form = new QFormLayout(group);

    // 多播使能
    m_multicastCheck = new QCheckBox(tr("启用多播"), group);
    QObject::connect(m_multicastCheck, &QCheckBox::toggled,
                     this, &UdpConfigWidget::configChanged);
    form->addRow(m_multicastCheck);

    // 多播组地址
    m_multicastAddr = new QLineEdit(group);
    m_multicastAddr->setPlaceholderText(tr("如 224.0.0.1"));
    m_multicastAddr->setEnabled(false);
    QObject::connect(m_multicastAddr, &QLineEdit::textChanged,
                     this, &UdpConfigWidget::configChanged);
    form->addRow(tr("多播组地址:"), m_multicastAddr);

    // 多播源地址（SSM）
    m_multicastSource = new QLineEdit(group);
    m_multicastSource->setPlaceholderText(tr("可选，源特定多播"));
    m_multicastSource->setEnabled(false);
    QObject::connect(m_multicastSource, &QLineEdit::textChanged,
                     this, &UdpConfigWidget::configChanged);
    form->addRow(tr("多播源地址:"), m_multicastSource);

    // 复选框联动
    QObject::connect(m_multicastCheck, &QCheckBox::toggled, m_multicastAddr, &QLineEdit::setEnabled);
    QObject::connect(m_multicastCheck, &QCheckBox::toggled, m_multicastSource, &QLineEdit::setEnabled);

    return group;
}

TransportConfig UdpConfigWidget::getConfig() const
{
    TransportConfig cfg;
    cfg.transportType = QString(UDP);
    cfg.localAddress  = m_localAddressCombo->currentData().toString();
    cfg.localPort     = static_cast<quint16>(m_localPortSpin->value());
    cfg.remoteAddress = m_remoteAddressEdit->text().trimmed();
    cfg.remotePort    = static_cast<quint16>(m_remotePortSpin->value());
    cfg.recvBufferSize = m_recvBufferSpin->value() * 1024;
    cfg.sendBufferSize = m_sendBufferSpin->value() * 1024;

    // 多播特有参数存入 extra
    if (m_multicastCheck && m_multicastCheck->isChecked()) {
        cfg.extra["multicast"]       = true;
        cfg.extra["multicastGroup"]  = m_multicastAddr->text().trimmed();
        cfg.extra["multicastSource"] = m_multicastSource->text().trimmed();
    }

    return cfg;
}

void UdpConfigWidget::setConfig(const TransportConfig& cfg)
{
    // 本地地址
//    int idx = m_localAddressCombo->findData(cfg.localAddress);
//    if (idx >= 0) {
//        m_localAddressCombo->setCurrentIndex(idx);
//    }


    m_localAddressCombo->setCurrentText(cfg.localAddress);
    m_localPortSpin->setValue(cfg.localPort);
    m_remoteAddressEdit->setText(cfg.remoteAddress);
    m_remotePortSpin->setValue(cfg.remotePort);
    m_recvBufferSpin->setValue(cfg.recvBufferSize / 1024);
    m_sendBufferSpin->setValue(cfg.sendBufferSize / 1024);

    // 多播
    if (m_multicastCheck) {
        bool mc = cfg.extra.value("multicast", false).toBool();
        m_multicastCheck->setChecked(mc);
        m_multicastAddr->setText(cfg.extra.value("multicastGroup").toString());
        m_multicastSource->setText(cfg.extra.value("multicastSource").toString());
    }
}
}
