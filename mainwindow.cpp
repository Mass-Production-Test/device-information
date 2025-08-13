#include <QDebug>
#include <QKeyEvent>
#include <QFinalState>
#include <QDir>

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Process_state.h"
#include "Shell_interactive_process.h"

#define INFO_FILE "/tmp/config/device.info"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_Machine = new QStateMachine(this);
    Shell_Interactive_Process* process = new Shell_Interactive_Process(this);
    process->setProgram("/bin/bash");
    process->setShowErrorAsStandard(true);
    process->Connect();
    m_Shell = process;

    ui->pushButton_Save->hide();
    m_interceptor = new KeyInterceptor;
    mount_config();
}

MainWindow::~MainWindow()
{
    delete m_interceptor;
    delete ui;
}

void MainWindow::on_lineEdit_Model_textChanged(const QString &arg1)
{
    if(arg1 == "7e0217e5ecfa3855d2fd0f39e2d8b3da")
    {
        ui->lineEdit_Model->setReadOnly(false);
        ui->lineEdit_SN->setReadOnly(false);
        ui->lineEdit_SKU_ID->setReadOnly(false);
        ui->lineEdit_SKU_STR->setReadOnly(false);
        ui->pushButton_Save->show();
        ui->lineEdit_Model->clear();

        ui->lineEdit_Model->removeEventFilter(m_interceptor);
    }
}

void MainWindow::on_pushButton_Save_clicked()
{
    m_Ini->beginGroup("Main");
        m_Ini->setValue("Model", ui->lineEdit_Model->text());
        m_Ini->setValue("SN", ui->lineEdit_SN->text());
    m_Ini->endGroup();
    m_Ini->beginGroup("SKU");
        m_Ini->setValue("ID", ui->lineEdit_SKU_ID->text());
        m_Ini->setValue("STR", ui->lineEdit_SKU_STR->text());
        m_Ini->endGroup();
    m_Ini->sync();

    ui->lineEdit_Model->setReadOnly(true);
    ui->lineEdit_SN->setReadOnly(true);
    ui->lineEdit_SKU_ID->setReadOnly(true);
    ui->lineEdit_SKU_STR->setReadOnly(true);
    ui->pushButton_Save->hide();
}


void MainWindow::on_pushButton_Exit_clicked()
{
    exit(0);
}

void MainWindow::mount_config()
{
    QFinalState* Done = new QFinalState(m_Machine);
    Process_State* checkMount = new Process_State("checkMount", m_Shell, 2000, m_Machine);
    Process_State* formatDisk = new Process_State("formatDisk", m_Shell, m_Machine);
    Process_State* mountDisk = new Process_State("mountDisk", m_Shell, m_Machine);
    Process_State* getConfig = new Process_State("getConfig", m_Shell, m_Machine);

    checkMount->on_Succeeded(getConfig);
    checkMount->on_Timeout(mountDisk);
    checkMount->setStart([this]() -> void {
        m_Shell->Send_Data("df\n");
    });
    checkMount->setFunction([](const QString &line) -> Process_State::SWITCH_STATE
    {
        Process_State::SWITCH_STATE result = Process_State::SWITCH_STATE::STATE_KEEP_GOING;

        if(line.startsWith("/dev/mtdblock3"))
        {
            result = Process_State::SWITCH_STATE::STATE_SUCCESS;
        }
        return result;
    });

    formatDisk->on_Succeeded(mountDisk);
    formatDisk->setStart([this]() -> void {
        m_Shell->Send_Data("mkfs.ext4 /dev/mtdblock3\n");
        m_Shell->Send_Data("echo $?\n");
    });
    formatDisk->setFunction([](const QString &line) -> Process_State::SWITCH_STATE
    {
        Process_State::SWITCH_STATE result = Process_State::SWITCH_STATE::STATE_KEEP_GOING;

        if(line == "0")
        {
            result = Process_State::SWITCH_STATE::STATE_SUCCESS;
        }
        return result;
    });

    mountDisk->on_Succeeded(getConfig);
    mountDisk->on_Fail(formatDisk);
    mountDisk->setStart([this]() -> void {
        QDir().mkpath("/tmp/config");
        m_Shell->Send_Data("mount /dev/mtdblock3 /tmp/config\n");
        m_Shell->Send_Data("echo $?\n");
    });
    mountDisk->setFunction([](const QString &line) -> Process_State::SWITCH_STATE
    {
        Process_State::SWITCH_STATE result = Process_State::SWITCH_STATE::STATE_KEEP_GOING;

        if(line == "32")
        {
            result = Process_State::SWITCH_STATE::STATE_FAIL;
        }
        if(line == "0")
        {
            result = Process_State::SWITCH_STATE::STATE_SUCCESS;
        }

        return result;
    });

    getConfig->on_Succeeded(Done);
    getConfig->setStart([this]() -> void {
        m_Shell->Send_Data("echo $?\n");
    });
    getConfig->setFunction([this](const QString &line) -> Process_State::SWITCH_STATE
    {
        Process_State::SWITCH_STATE result = Process_State::SWITCH_STATE::STATE_KEEP_GOING;

        if(line == "0")
        {
            result = Process_State::SWITCH_STATE::STATE_SUCCESS;

            m_Ini = new QSettings(INFO_FILE, QSettings::IniFormat, this);
            m_Ini->beginGroup("Main");
                m_Info.insert("Model", m_Ini->value("Model").toString());
                m_Info.insert("SN", m_Ini->value("SN").toString());
            m_Ini->endGroup();
            m_Ini->beginGroup("SKU");
                m_Info.insert("SKU_ID", m_Ini->value("ID").toString());
                m_Info.insert("SKU_STR", m_Ini->value("STR").toString());
            m_Ini->endGroup();


            if(m_Info.value("Model").isEmpty())
            {
                ui->lineEdit_Model->setReadOnly(false);
                ui->lineEdit_SN->setReadOnly(false);
                ui->lineEdit_SKU_ID->setReadOnly(false);
                ui->lineEdit_SKU_STR->setReadOnly(false);
                ui->pushButton_Save->show();
            }
            else {
                ui->lineEdit_Model->installEventFilter(m_interceptor);
                ui->lineEdit_Model->setText(m_Info.value("Model"));
                ui->lineEdit_SN->setText(m_Info.value("SN"));
                ui->lineEdit_SKU_ID->setText(m_Info.value("SKU_ID"));
                ui->lineEdit_SKU_STR->setText(m_Info.value("SKU_STR"));
            }
        }

        return result;
    });

    m_Machine->setInitialState(checkMount);
    m_Machine->start();
}

