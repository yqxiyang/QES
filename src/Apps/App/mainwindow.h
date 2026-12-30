#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "QESCore/Module.h"
#include "QESCore/MethodRegistry.h"
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow,public QES::Module
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();


    QES_CLASS(MainWindow)
    void setText(QString txt);
    ON(setText,setText)
private:
    Ui::MainWindow *ui;

    // ON 会取 &setText 生成内省类型，必须放在 setText 声明之后

};
#endif // MAINWINDOW_H
