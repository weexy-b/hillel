#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QThread>
#include "collats.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void operate(uint64_t limit, int threadCount);

private slots:
    void startButton_clicked();
    void stopButton_clicked();
    void exitButton_clicked();
    void slider_valueChanged(int value);

    void handleResults(uint64_t number, uint64_t steps, long long timeMs, QString msg);

private:
    Ui::MainWindow *ui;
    QThread *workerThread;
    Collats *worker;
};

#endif // MAINWINDOW_H
