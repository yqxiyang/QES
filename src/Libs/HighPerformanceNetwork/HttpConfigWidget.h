/**
 * @file    HttpConfigWidget.h
 * @brief   HTTP 服务配置界面（预留）
 */
#ifndef HTTPCONFIGWIDGET_H
#define HTTPCONFIGWIDGET_H

#include "INetworkConfigWidget.h"
namespace HPN {
class QTextEdit;

class HPN_EXPORT HttpConfigWidget : public INetworkConfigWidget
{
    Q_OBJECT
public:
    explicit HttpConfigWidget(QWidget* parent = nullptr);

    TransportConfig getConfig() const override;
    void setConfig(const TransportConfig& cfg) override;
    QString transportType() const override { return QStringLiteral("HTTP"); }

    QWidget* createCustomSection(QWidget* parent) override;

private:
    QLineEdit* m_basePathEdit = nullptr;
    QSpinBox*  m_threadCountSpin = nullptr;
};
}
#endif // HTTPCONFIGWIDGET_H
