#ifndef FRAME_H
#define FRAME_H
#include <QDebug>
#include <QFrame>
#include <QESCore/Module.h>
#include <QESCore/Plugin.h>
#include <QESCore/MethodRegistry.h>
namespace Ui {
class Frame;
}

class Frame : public QFrame ,public QES::Module
{
    Q_OBJECT

public:
    explicit Frame(QWidget *parent = nullptr);
    ~Frame();

    PB(add,int ,int)

    PB(setText,QString)





private slots:
    void on_pushButton_clicked();

private:
    Ui::Frame *ui;
};

REG(Frame)



class UITest :public QObject, public QES::Module
{
    Q_OBJECT
    UITest();
};

#endif // FRAME_H
