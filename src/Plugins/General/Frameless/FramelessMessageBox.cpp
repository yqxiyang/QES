#include "FramelessMessageBox.h"

#include "FramelessDialog.h"
#include "TitleBar.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace QES {
namespace frameless {

namespace {

QStyle::StandardPixmap iconPixmap(QMessageBox::Icon icon)
{
    switch (icon) {
    case QMessageBox::Information: return QStyle::SP_MessageBoxInformation;
    case QMessageBox::Warning:     return QStyle::SP_MessageBoxWarning;
    case QMessageBox::Critical:    return QStyle::SP_MessageBoxCritical;
    case QMessageBox::Question:    return QStyle::SP_MessageBoxQuestion;
    default:                       return QStyle::SP_CustomBase;
    }
}

} // namespace

// =====================================================================
// 标准按钮中文文本
// QMessageBox::StandardButton 与 QDialogButtonBox::StandardButton 枚举值一致
// =====================================================================

QString FramelessMessageBox::buttonText(QMessageBox::StandardButton button)
{
    switch (button) {
    case QMessageBox::Ok:              return QStringLiteral("确定");
    case QMessageBox::Open:            return QStringLiteral("打开");
    case QMessageBox::Save:            return QStringLiteral("保存");
    case QMessageBox::SaveAll:         return QStringLiteral("全部保存");
    case QMessageBox::Yes:             return QStringLiteral("是");
    case QMessageBox::YesToAll:        return QStringLiteral("全部是");
    case QMessageBox::No:              return QStringLiteral("否");
    case QMessageBox::NoToAll:         return QStringLiteral("全部否");
    case QMessageBox::Abort:           return QStringLiteral("中止");
    case QMessageBox::Retry:           return QStringLiteral("重试");
    case QMessageBox::Ignore:          return QStringLiteral("忽略");
    case QMessageBox::Close:           return QStringLiteral("关闭");
    case QMessageBox::Cancel:          return QStringLiteral("取消");
    case QMessageBox::Discard:         return QStringLiteral("放弃");
    case QMessageBox::Help:            return QStringLiteral("帮助");
    case QMessageBox::Apply:           return QStringLiteral("应用");
    case QMessageBox::Reset:           return QStringLiteral("重置");
    case QMessageBox::RestoreDefaults: return QStringLiteral("恢复默认");
    default:                           return QString();
    }
}

// =====================================================================
// 便捷接口
// =====================================================================

int FramelessMessageBox::show(QWidget* parent,
                              const QString& title,
                              const QString& text,
                              QMessageBox::StandardButtons buttons,
                              QMessageBox::StandardButton defaultButton,
                              QMessageBox::Icon icon)
{
    FramelessWindowOptions opt;
    opt.title = title;
    opt.resizable = false;
    FramelessDialog dlg(parent, opt);
    dlg.setWindowTitle(title);
    dlg.setWindowModality(Qt::ApplicationModal);

    QVBoxLayout* area = qobject_cast<QVBoxLayout*>(dlg.contentArea()->layout());
    if (!area) {
        return QMessageBox::NoButton;
    }

    QHBoxLayout* row = new QHBoxLayout;
    row->setSpacing(12);
    const QStyle::StandardPixmap pm = iconPixmap(icon);
    if (pm != QStyle::SP_CustomBase) {
        QLabel* iconLabel = new QLabel(&dlg);
        iconLabel->setPixmap(QApplication::style()->standardPixmap(pm));
        iconLabel->setAlignment(Qt::AlignTop);
        row->addWidget(iconLabel, 0, Qt::AlignTop);
    }
    QLabel* textLabel = new QLabel(text, &dlg);
    textLabel->setWordWrap(true);
    textLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
    row->addWidget(textLabel, 1);
    area->addLayout(row);

    // QMessageBox 与 QDialogButtonBox 的 StandardButton 枚举值一致但类型不同
    const QDialogButtonBox::StandardButtons boxButtons =
        QDialogButtonBox::StandardButtons(static_cast<int>(buttons));
    QDialogButtonBox* box = new QDialogButtonBox(boxButtons, Qt::Horizontal, &dlg);
    // 项目不加载 Qt 翻译文件，显式把标准按钮替换成中文文本
    const QList<QAbstractButton*> btnList = box->buttons();
    for (int i = 0; i < btnList.size(); ++i) {
        QAbstractButton* b = btnList.at(i);
        const QMessageBox::StandardButton sb = QMessageBox::StandardButton(
            static_cast<int>(box->standardButton(b)));
        const QString cn = buttonText(sb);
        if (!cn.isEmpty()) {
            b->setText(cn);
        }
    }
    area->addWidget(box);
    if (defaultButton != QMessageBox::NoButton) {
        if (QPushButton* b = box->button(
                QDialogButtonBox::StandardButton(static_cast<int>(defaultButton)))) {
            b->setDefault(true);
            b->setFocus();
        }
    }
    QObject::connect(box, &QDialogButtonBox::clicked, &dlg,
                     [&dlg, box](QAbstractButton* button) {
                         dlg.done(box->standardButton(button));
                     });
    // 标题栏关闭按钮等价于拒绝
    QObject::connect(dlg.titleBar()->systemButton(TitleBar::Close),
                     &QPushButton::clicked, &dlg, &QDialog::reject);

    dlg.adjustSize();
    return dlg.exec();
}

int FramelessMessageBox::information(QWidget* parent, const QString& title,
                                     const QString& text,
                                     QMessageBox::StandardButtons buttons,
                                     QMessageBox::StandardButton defaultButton)
{
    return show(parent, title, text, buttons, defaultButton, QMessageBox::Information);
}

int FramelessMessageBox::question(QWidget* parent, const QString& title,
                                  const QString& text,
                                  QMessageBox::StandardButtons buttons,
                                  QMessageBox::StandardButton defaultButton)
{
    return show(parent, title, text, buttons, defaultButton, QMessageBox::Question);
}

int FramelessMessageBox::warning(QWidget* parent, const QString& title,
                                 const QString& text,
                                 QMessageBox::StandardButtons buttons,
                                 QMessageBox::StandardButton defaultButton)
{
    return show(parent, title, text, buttons, defaultButton, QMessageBox::Warning);
}

int FramelessMessageBox::critical(QWidget* parent, const QString& title,
                                  const QString& text,
                                  QMessageBox::StandardButtons buttons,
                                  QMessageBox::StandardButton defaultButton)
{
    return show(parent, title, text, buttons, defaultButton, QMessageBox::Critical);
}

void FramelessMessageBox::about(QWidget* parent, const QString& title,
                                const QString& text)
{
    show(parent, title, text, QMessageBox::Ok, QMessageBox::Ok, QMessageBox::NoIcon);
}

} // namespace frameless
} // namespace QES
