#include "FramelessWidget.h"

#include "FramelessWindowHelper.h"
#include "TitleBar.h"

namespace QES {
namespace frameless {

FramelessWidget::FramelessWidget(QWidget* parent,
                                 const FramelessWindowOptions& options)
    : QWidget(parent)
    , m_titleBar(nullptr)
    , m_content(nullptr)
    , m_layout(nullptr)
    , m_options(options)
{
    setupChrome(options);
}

FramelessWidget::~FramelessWidget()
{
    FramelessWindowHelper::instance()->detach(this);
}

void FramelessWidget::setupChrome(const FramelessWindowOptions& options)
{
    FramelessWindowOptions opt = options;
    const FramelessWindowOptions def = FramelessWindowHelper::instance()->defaults();
    if (opt.titleBarHeight <= 0) {
        opt.titleBarHeight = def.titleBarHeight > 0 ? def.titleBarHeight : 32;
    }
    if (opt.resizeBorder <= 0) {
        opt.resizeBorder = def.resizeBorder > 0 ? def.resizeBorder : 6;
    }
    m_options = opt;
    m_titleBar = detail::installChrome(this, &m_content, &m_layout, opt);
}

TitleBar* FramelessWidget::titleBar() const
{
    return m_titleBar;
}

QWidget* FramelessWidget::contentArea() const
{
    return m_content;
}

void FramelessWidget::setContent(QWidget* content)
{
    detail::replaceContent(m_content, content);
}

void FramelessWidget::setResizable(bool on)
{
    m_options.resizable = on;
    FramelessWindowHelper::instance()->attach(this, m_titleBar, m_options);
}

bool FramelessWidget::resizable() const
{
    return m_options.resizable;
}

void FramelessWidget::setResizeBorder(int border)
{
    m_options.resizeBorder = border > 0 ? border : 6;
    FramelessWindowHelper::instance()->attach(this, m_titleBar, m_options);
}

int FramelessWidget::resizeBorder() const
{
    return m_options.resizeBorder;
}

} // namespace frameless
} // namespace QES
