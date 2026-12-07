#ifndef QES_DEMO_DEMOPANEL_H
#define QES_DEMO_DEMOPANEL_H

#include <QWidget>

class QLabel;
class QPushButton;

/**
 * @brief 示例停靠面板：一个标签 + 一个按钮
 *
 * 界面插件里的普通 QWidget，不需要继承任何框架类；
 * 框架只通过 ViewFactory 要一个 QWidget*。
 */
class DemoPanel : public QWidget
{
    Q_OBJECT

public:
    explicit DemoPanel(QWidget* parent = nullptr);

private slots:
    void onIncrease();

private:
    QLabel*      m_label;
    QPushButton* m_button;
    int          m_count;
};

#endif // QES_DEMO_DEMOPANEL_H
