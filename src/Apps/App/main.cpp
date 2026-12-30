#include "mainwindow.h"

#include <QDebug>
#include <QMessageBox>
#include <QESCore/Application.h>
#include <QDir>


#include <tuple>
#include <type_traits>
#include <utility>
#include <stdexcept>
#include <cstddef>
#include <QESCore/Reflection.h>





int main(int argc, char *argv[])
{
    QES::Application a(argc, argv);
//    MainWindow w;
//    w.show();
//    auto v = QES::fwdetail::Reflection::instance()->all();
//    auto bigen =  v.begin();
//    auto end   =  v.end();
//    while (bigen != end) {
//        qDebug()<<bigen->toString().c_str();

//        bigen ++;
//    }
//    QMessageBox::information(nullptr,a.applicationName(),QDir().absolutePath());
    return a.exec();
}
