/**
 * @file    HttpConfigWidget.cpp
 * @brief   HTTP 服务配置界面实现（预留）
 */
#include "HttpConfigWidget.h"
#include <QGroupBox>
#include <QFormLayout>
#include <QSpinBox>
namespace HPN {
HttpConfigWidget::HttpConfigWidget(QWidget* parent)
    : INetworkConfigWidget(parent)
{
    // HTTP 不需要远端地址（服务端监听）
    m_remoteAddressEdit->setVisible(false);
    m_remotePortSpin->setVisible(false);

    if (m_customLayout && m_customLayout->count() == 0) {
        auto* custom = createCustomSection(this);
        if (custom) {
            m_customLayout->addWidget(custom);
        }
    }
}

QWidget* HttpConfigWidget::createCustomSection(QWidget* parent)
{
    auto* group = new QGroupBox(tr("HTTP 服务配置"), parent);
    auto* form = new QFormLayout(group);

    m_basePathEdit = new QLineEdit(group);
    m_basePathEdit->setPlaceholderText(tr("/api"));
    m_basePathEdit->setText("/api");
    m_basePathEdit->setMinimumWidth(140);
    QObject::connect(m_basePathEdit, &QLineEdit::textChanged,
                     this, &HttpConfigWidget::configChanged);
    form->addRow(tr("API 基础路径:"), m_basePathEdit);

    m_threadCountSpin = new QSpinBox(group);
    m_threadCountSpin->setRange(1, 64);
    m_threadCountSpin->setValue(4);
    m_threadCountSpin->setMinimumWidth(140);
    QObject::connect(m_threadCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &HttpConfigWidget::configChanged);
    form->addRow(tr("工作线程数:"), m_threadCountSpin);

    return group;
}

TransportConfig HttpConfigWidget::getConfig() const
{
    TransportConfig cfg;
    cfg.transportType = QStringLiteral("HTTP");
    cfg.localAddress  = m_localAddressCombo->currentData().toString();
    cfg.localPort     = static_cast<quint16>(m_localPortSpin->value());
    cfg.recvBufferSize = m_recvBufferSpin->value() * 1024;
    cfg.sendBufferSize = m_sendBufferSpin->value() * 1024;

    cfg.extra["basePath"]    = m_basePathEdit->text().trimmed();
    cfg.extra["threadCount"] = m_threadCountSpin->value();
    return cfg;
}

void HttpConfigWidget::setConfig(const TransportConfig& cfg)
{
    int idx = m_localAddressCombo->findData(cfg.localAddress);
    if (idx >= 0) {
        m_localAddressCombo->setCurrentIndex(idx);
    }
    m_localPortSpin->setValue(cfg.localPort);
    m_recvBufferSpin->setValue(cfg.recvBufferSize / 1024);
    m_sendBufferSpin->setValue(cfg.sendBufferSize / 1024);

    if (m_basePathEdit) {
        m_basePathEdit->setText(cfg.extra.value("basePath", "/api").toString());
    }
    if (m_threadCountSpin) {
        m_threadCountSpin->setValue(cfg.extra.value("threadCount", 4).toInt());
    }
}
}
