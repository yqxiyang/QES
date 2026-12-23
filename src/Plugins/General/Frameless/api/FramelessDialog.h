#ifndef QES_FRAMELESS_DIALOG_H
#define QES_FRAMELESS_DIALOG_H

#include "FramelessWindowOptions.h"

#include <QDialog>

class QVBoxLayout;

namespace QES {
namespace frameless {

class TitleBar;

/**
 * @brief 通用无边框 Dialog
 *
 * 与 FramelessWidget 同样的标题栏 / 内容区，额外保留 QDialog 的
 * exec()/accept()/reject() 语义；默认隐藏最小化与最大化按钮。
 */
class FRAMELESS_EXPORT FramelessDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FramelessDialog(QWidget* parent = nullptr,
                             const FramelessWindowOptions& options = FramelessWindowOptions());
    ~FramelessDialog() Q_DECL_OVERRIDE;

    TitleBar* titleBar() const;
    QWidget*  contentArea() const;
    void setContent(QWidget* content);

    void setResizable(bool on);
    bool resizable() const;

private:
    void setupChrome(const FramelessWindowOptions& options);

    TitleBar*   m_titleBar;
    QWidget*    m_content;
    QVBoxLayout* m_layout;
    FramelessWindowOptions m_options;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_DIALOG_H
