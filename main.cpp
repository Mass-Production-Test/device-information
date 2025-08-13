#include "mainwindow.h"

#include <QApplication>
#include <QCryptographicHash>

int main(int argc, char *argv[])
{
    // QString blah = QString(QCryptographicHash::hash(("Carrol Factory"),QCryptographicHash::Md5).toHex());
    // qDebug() << blah;


    QApplication a(argc, argv);
    MainWindow w;
    w.setWindowState(Qt::WindowFullScreen);
    w.setWindowFlags(Qt::FramelessWindowHint);
    w.show();
    return a.exec();
}
