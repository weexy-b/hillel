#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "collats.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->spinBox->setRange(1, 2000000000);
    ui->spinBox->setValue(1000000);

    int maxThreads = std::thread::hardware_concurrency();
    if (maxThreads == 0) maxThreads = 4;

    ui->slider->setRange(1, maxThreads);
    ui->slider->setValue(maxThreads);
    ui->labelThread->setText(QString::number(maxThreads));

    workerThread = new QThread(this);

    worker = new Collats();
    worker->moveToThread(workerThread);

    connect(workerThread, &QThread::finished, worker, &QObject::deleteLater);

    workerThread->start();

    connect(this, &MainWindow::operate, worker, &Collats::process);
    connect(worker, &Collats::finished, this, &MainWindow::handleResults);

    connect(ui->StartButton, &QPushButton::clicked, this, &MainWindow::startButton_clicked);
    connect(ui->StopButton, &QPushButton::clicked, this, &MainWindow::stopButton_clicked);
    connect(ui->ExitButton, &QPushButton::clicked, this, &MainWindow::exitButton_clicked);
    connect(ui->slider, &QSlider::valueChanged, this, &MainWindow::slider_valueChanged);

}

MainWindow::~MainWindow()
{

    worker->stop();
    workerThread->quit();
    workerThread->wait();

    delete ui;
}

void MainWindow::startButton_clicked()
{
    ui->StartButton->setEnabled(false);
    ui->StopButton->setEnabled(true);
    ui->spinBox->setEnabled(false);
    ui->slider->setEnabled(false);
    ui->ExitButton->setEnabled(false);

    ui->textOutput->clear();
    ui->textOutput->append("Статус: Розрахунок ");

    uint64_t limit = ui->spinBox->value();
    int threads = ui->slider->value();

    emit operate(limit, threads);
}

void MainWindow::stopButton_clicked()
{
    worker->stop();
    ui->textOutput->append("Статус: Очікування зупинки ");
}

void MainWindow:: slider_valueChanged(int value)
{
    ui->labelThread->setText(QString::number(value));
}

void MainWindow::exitButton_clicked()
{
    close();
}

void MainWindow::handleResults(uint64_t number, uint64_t steps, long long timeMs, QString msg)
{
    ui->textOutput->append("-----------------------------");
    ui->textOutput->append(msg);

    if (!msg.contains("Помилка") && !msg.contains("Зупинено"))
    {
        QString res = QString("Число: %1\nДовжина ланцюга: %2\nЧас: %3 мс")
                          .arg(number)
                          .arg(steps)
                          .arg(timeMs);
        ui->textOutput->append(res);
    }

    ui->StartButton->setEnabled(true);
    ui->StopButton->setEnabled(false);
    ui->spinBox->setEnabled(true);
    ui->slider->setEnabled(true);
    ui->ExitButton->setEnabled(true);
}
