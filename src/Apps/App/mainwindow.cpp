#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QThread>
#include <QDebug>
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setText(QString txt)
{
    qDebug()<<Q_FUNC_INFO<<txt<<QThread::currentThreadId();
    ui->textBrowser->append(txt);
}

