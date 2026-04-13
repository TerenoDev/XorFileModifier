#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QThread>
#include <QTimer>
#include "filemodifierworker.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnBrowseOutput_clicked();
    void on_btnSetKey_clicked();
    void on_btnStart_clicked();
    void on_btnStop_clicked();
    void on_checkBoxTimer_stateChanged(int arg1);

    void updateTimerInterval(double val);
    void handleWorkerFinished();
    void appendLog(const QString &msg);

private:
    Ui::MainWindow *ui;
    QThread workerThread;
    FileModifierWorker *worker;
    QByteArray currentKey;
    QTimer *pollTimer;

    void startWorker();
};

#endif