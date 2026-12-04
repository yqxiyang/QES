#include "Frame.h"
#include "ui_Frame.h"
#include <QThread>
Frame::Frame(QWidget *parent) :
    QFrame(parent),QES::Module(),
    ui(new Ui::Frame)
{
    ui->setupUi(this);
}

Frame::~Frame()
{
    delete ui;
}

void Frame::on_pushButton_clicked()
{
    QES::AnyType value = invokeEvent("setText",ui->lineEdit->text());
    qDebug()<<Q_FUNC_INFO<<QThread::currentThreadId();

}

UITest::UITest()
{

}
