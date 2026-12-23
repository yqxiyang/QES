#include "FramelessDialog.h"

#include "FramelessWindowHelper.h"
#include "TitleBar.h"

namespace QES {
namespace frameless {

FramelessDialog::FramelessDialog(QWidget* parent,
                                 const FramelessWindowOptions& options)
    : QDialog(parent)
    , m_titleBar(nullptr)
    , m_content(nullptr)
    , m_layout(nullptr)
    , m_options(options)
{
    setupChrome(options);
}

FramelessDialog::~FramelessDialog()
{
    FramelessWindowHelper::instance()->detach(this);
}

void FramelessDialog::setupChrome(const FramelessWindowOptions& options)
{
    FramelessWindowOptions opt = options;
    const FramelessWindowOptions def = FramelessWindowHelper::instance()->defaults();
    if (opt.titleBarHeight <= 0) {
        opt.titleBarHeight = def.titleBarHeight > 0 ? def.titleBarHeight : 32;
    }
    if (opt.resizeBorder <= 0) {
        opt.resizeBorder = def.resizeBorder > 0 ? def.resizeBorder : 6;
    }
    // 对话框默认只保留关闭按钮，避免"最小化后找不到窗口"
    opt.minimizable = false;
    opt.maximizable = false;
    m_options = opt;
    m_titleBar = detail::installChrome(this, &m_content, &m_layout, opt);
}

TitleBar* FramelessDialog::titleBar() const
{
    return m_titleBar;
}

QWidget* FramelessDialog::contentArea() const
{
    return m_content;
}

void FramelessDialog::setContent(QWidget* content)
{
    detail::replaceContent(m_content, content);
}

void FramelessDialog::setResizable(bool on)
{
    m_options.resizable = on;
    FramelessWindowHelper::instance()->attach(this, m_titleBar, m_options);
}

bool FramelessDialog::resizable() const
{
    return m_options.resizable;
}

} // namespace frameless
} // namespace QES
