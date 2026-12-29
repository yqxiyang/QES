#ifndef QES_FRAMELESS_MESSAGEBOX_H
#define QES_FRAMELESS_MESSAGEBOX_H

#include "Frameless_global.h"

#include <QMessageBox>
#include <QString>

namespace QES {
namespace frameless {

/**
 * @brief 无边框消息框（静态便捷接口，语义对齐 QMessageBox）
 *
 * show() 返回被点击的 QMessageBox::StandardButton 值；窗口标题栏、
 * 图标、文本与标准按钮全部由 FramelessDialog 承载，不依赖系统边框。
 * 标准按钮文本统一显示为中文，映射表见 buttonText()。
 */
class FRAMELESS_EXPORT FramelessMessageBox
{
public:
    /**
     * @brief 标准按钮的中文文本
     * @return 未识别的按钮返回空串（调用方可保留原文本）
     *
     * 覆盖 QMessageBox/QDialogButtonBox 的全部 StandardButton；项目不加载
     * Qt 翻译文件，故在此显式提供中文，避免按钮显示英文。
     */
    static QString buttonText(QMessageBox::StandardButton button);

    static int show(QWidget* parent,
                    const QString& title,
                    const QString& text,
                    QMessageBox::StandardButtons buttons = QMessageBox::Ok,
                    QMessageBox::StandardButton defaultButton = QMessageBox::NoButton,
                    QMessageBox::Icon icon = QMessageBox::Information);

    static int information(QWidget* parent, const QString& title, const QString& text,
                           QMessageBox::StandardButtons buttons = QMessageBox::Ok,
                           QMessageBox::StandardButton defaultButton = QMessageBox::NoButton);
    static int question(QWidget* parent, const QString& title, const QString& text,
                        QMessageBox::StandardButtons buttons = QMessageBox::Yes | QMessageBox::No,
                        QMessageBox::StandardButton defaultButton = QMessageBox::NoButton);
    static int warning(QWidget* parent, const QString& title, const QString& text,
                       QMessageBox::StandardButtons buttons = QMessageBox::Ok,
                       QMessageBox::StandardButton defaultButton = QMessageBox::NoButton);
    static int critical(QWidget* parent, const QString& title, const QString& text,
                        QMessageBox::StandardButtons buttons = QMessageBox::Ok,
                        QMessageBox::StandardButton defaultButton = QMessageBox::NoButton);

    static void about(QWidget* parent, const QString& title, const QString& text);
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_MESSAGEBOX_H
