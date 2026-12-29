#include "mainwindow.h"
#include "csvrepository.h"
#include "controller.h"
#include "jsonrepository.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    //CSVRepository repo("inventory.csv");
    JSONRepository repo("inventoryJ.json");

    Controller controller(repo);

    MainWindow w(controller);
    w.show();

    return a.exec();
}
