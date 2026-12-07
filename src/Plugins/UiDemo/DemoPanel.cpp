#include "DemoPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

DemoPanel::DemoPanel(QWidget* parent)
    : QWidget(parent)
    , m_label(new QLabel(QStringLiteral("点击次数：0"), this))
    , m_button(new QPushButton(QStringLiteral("点我 +1"), this))
    , m_count(0)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(m_label);
    layout->addWidget(m_button);
    layout->addStretch();

    connect(m_button, &QPushButton::clicked, this, &DemoPanel::onIncrease);
}

void DemoPanel::onIncrease()
{
    ++m_count;
    m_label->setText(QStringLiteral("点击次数：%1").arg(m_count));
}
