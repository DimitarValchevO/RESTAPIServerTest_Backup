#include "mainwindow.h"
#include "./ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(this, &MainWindow::log, this, &MainWindow::on_log);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_log(const QString &log)
{
    ui->textEdit->append(QString{log}.append("\n"));
}
