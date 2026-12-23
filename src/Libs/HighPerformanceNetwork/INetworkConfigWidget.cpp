/**
 * @file    INetworkConfigWidget.cpp
 * @brief   网络传输配置界面基类实现
 * @note    创建通用 IP/端口/缓冲区 配置行，子类在此基础上扩展
 */
#include "INetworkConfigWidget.h"
#include <QNetworkInterface>
#include <QLabel>
#include <QFormLayout>
#include <QGroupBox>
namespace HPN {
INetworkConfigWidget::INetworkConfigWidget(QWidget* parent)
    : QWidget(parent)
{
    buildDefaultUi();
}

INetworkConfigWidget::~INetworkConfigWidget()
{
}

QWidget* INetworkConfigWidget::createCustomSection(QWidget* parent)
{
    Q_UNUSED(parent)
    return nullptr;
}

void INetworkConfigWidget::hideRemote()
{
    formLayout->removeRow(2);
    formLayout->removeRow(2);
}

void INetworkConfigWidget::buildDefaultUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // ========== 通用配置组 ==========
    auto* commonGroup = new QGroupBox(tr("通用网络配置"), this);
    formLayout = new QFormLayout(commonGroup);

    // 本地地址（下拉框，自动填充所有本机 IP）
    m_localAddressCombo = new QComboBox(this);
    m_localAddressCombo->setMinimumWidth(140);
    m_localAddressCombo->addItem(tr("所有地址 (0.0.0.0)"), QString(""));
    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const auto& iface : interfaces) {
        if (iface.flags() & QNetworkInterface::IsUp) {
            const auto entries = iface.addressEntries();
            for (const auto& entry : entries) {
                const auto ip = entry.ip();
                if (ip.protocol() == QAbstractSocket::IPv4Protocol) {
                    m_localAddressCombo->addItem(
                        QString("%1 (%2)").arg(iface.humanReadableName(), ip.toString()),
                        ip.toString());
                }
            }
        }
    }
    QObject::connect(m_localAddressCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                     this, &INetworkConfigWidget::configChanged);
    formLayout->addRow(tr("本地地址:"), m_localAddressCombo);

    // 本地端口
    m_localPortSpin = new QSpinBox(this);
    m_localPortSpin->setRange(1, 65535);
    m_localPortSpin->setMinimumWidth(140);
    QObject::connect(m_localPortSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &INetworkConfigWidget::configChanged);
    formLayout->addRow(tr("本地端口:"), m_localPortSpin);

    // 远端地址
    m_remoteAddressEdit = new QLineEdit(this);
    m_remoteAddressEdit->setMinimumWidth(140);
    m_remoteAddressEdit->setPlaceholderText(tr("如 192.168.1.100"));
    QObject::connect(m_remoteAddressEdit, &QLineEdit::textChanged,
                     this, &INetworkConfigWidget::configChanged);
    formLayout->addRow(tr("远端地址:"), m_remoteAddressEdit);

    // 远端端口
    m_remotePortSpin = new QSpinBox(this);
    m_remotePortSpin->setRange(1, 65535);
    m_remotePortSpin->setMinimumWidth(140);
    QObject::connect(m_remotePortSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &INetworkConfigWidget::configChanged);
    formLayout->addRow(tr("远端端口:"), m_remotePortSpin);

    // 接收缓冲区
    m_recvBufferSpin = new QSpinBox(this);
    m_recvBufferSpin->setRange(1, 1048576);   // 1KB ~ 1MB
    m_recvBufferSpin->setSuffix(" KB");
    m_recvBufferSpin->setMinimumWidth(140);
    m_recvBufferSpin->setValue(64);            // 默认 64KB
    m_recvBufferSpin->setSingleStep(16);
    QObject::connect(m_recvBufferSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &INetworkConfigWidget::configChanged);
    formLayout->addRow(tr("接收缓冲区:"), m_recvBufferSpin);

    // 发送缓冲区
    m_sendBufferSpin = new QSpinBox(this);
    m_sendBufferSpin->setRange(1, 1048576);
    m_sendBufferSpin->setSuffix(" KB");
    m_sendBufferSpin->setMinimumWidth(140);
    m_sendBufferSpin->setValue(64);
    m_sendBufferSpin->setSingleStep(16);
    QObject::connect(m_sendBufferSpin, QOverload<int>::of(&QSpinBox::valueChanged),
                     this, &INetworkConfigWidget::configChanged);
    formLayout->addRow(tr("发送缓冲区:"), m_sendBufferSpin);

    mainLayout->addWidget(commonGroup);

    // ========== 自定义扩展区域 ==========
    m_customLayout = new QVBoxLayout();
    mainLayout->addLayout(m_customLayout);

    // 尝试加载子类的自定义配置
    auto* custom = createCustomSection(this);
    if (custom) {
        m_customLayout->addWidget(custom);
    }

    mainLayout->addStretch();
}
}
