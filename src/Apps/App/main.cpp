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







int main(int argc, char *argv[])
{
    QES::Application a(argc, argv);
    MainWindow w;
    w.show();
//    QMessageBox::information(nullptr,a.applicationName(),QDir().absolutePath());
    return a.exec();
}
