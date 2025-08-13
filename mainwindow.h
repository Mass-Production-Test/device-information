#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSettings>
#include <QStateMachine>

#include "keyinterceptor.h"
#include "Shell_interactive.h"


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:


    void on_lineEdit_Model_textChanged(const QString &arg1);

    void on_pushButton_Save_clicked();

    void on_pushButton_Exit_clicked();

    void mount_config();

private:
    Ui::MainWindow *        ui;
    QSettings*              m_Ini;
    QMap<QString , QString> m_Info;
    KeyInterceptor *        m_interceptor;
    QStateMachine*          m_Machine;
    Shell_Interactive*      m_Shell;
};
#endif // MAINWINDOW_H
