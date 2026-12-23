#ifndef QES_FRAMELESS_WIDGET_H
#define QES_FRAMELESS_WIDGET_H

#include "FramelessWindowOptions.h"

#include <QWidget>

class QVBoxLayout;

namespace QES {
namespace frameless {

class TitleBar;

/**
 * @brief 通用无边框 Widget
 *
 * 自带标题栏 + 内容区；调用方只需往 contentArea() 放控件或 setContent()。
 * 拖拽移动、8 向缩放、双击最大化由 FramelessWindowHelper 统一处理。
 */
class FRAMELESS_EXPORT FramelessWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FramelessWidget(QWidget* parent = nullptr,
                             const FramelessWindowOptions& options = FramelessWindowOptions());
    ~FramelessWidget() Q_DECL_OVERRIDE;

    /// 内置标题栏（可继续 addLeftWidget/addToolButton 等）
    TitleBar* titleBar() const;

    /// 内容容器，所有权在本窗口
    QWidget* contentArea() const;

    /// 设置唯一内容控件（替换已有内容，所有权移交内容区）
    void setContent(QWidget* content);

    void setResizable(bool on);
    bool resizable() const;

    void setResizeBorder(int border);
    int  resizeBorder() const;

private:
    void setupChrome(const FramelessWindowOptions& options);

    TitleBar*   m_titleBar;
    QWidget*    m_content;
    QVBoxLayout* m_layout;
    FramelessWindowOptions m_options;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_WIDGET_H
