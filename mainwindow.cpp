#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->comboBoxConflict->addItem("Перезаписывать");
    ui->comboBoxConflict->addItem("Добавлять счетчик");

    currentKey = QByteArray(8, 0x00);
    ui->lineEditKey->setText(currentKey.toHex(' '));

    pollTimer = new QTimer(this);
    pollTimer->setInterval(ui->spinBoxInterval->value() * 1000);

    connect(ui->spinBoxInterval, SIGNAL(valueChanged(double)),
            this, SLOT(updateTimerInterval(double)));

    worker = new FileModifierWorker();
    worker->moveToThread(&workerThread);

    connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);

    connect(pollTimer, &QTimer::timeout, worker, &FileModifierWorker::processTimerScan);

    connect(worker, &FileModifierWorker::logMessage, this, &MainWindow::appendLog);

    connect(worker, &FileModifierWorker::progressValue, this, [this](int value){
        appendLog(QString(">>> ПРОГРЕСС: %1").arg(value));
        ui->progressBar->setValue(value);
    });

    connect(worker, &FileModifierWorker::progressRange, this, [this](int min, int max){
        appendLog(QString(">>> ДИАПАЗОН: %1 - %2").arg(min).arg(max));
        ui->progressBar->setRange(min, max);
        ui->progressBar->setValue(min);
    });

    connect(worker, &FileModifierWorker::processingStarted, [this](){
        ui->btnStart->setEnabled(false);
        ui->btnStop->setEnabled(true);
        ui->progressBar->setValue(0);  // Сброс прогресса
        appendLog("=== НАЧАЛО ОБРАБОТКИ ===");
    });

    connect(worker, &FileModifierWorker::processingFinished, this, &MainWindow::handleWorkerFinished);

    workerThread.start();

    appendLog("Программа готова к работе.");
}

MainWindow::~MainWindow()
{
    worker->requestStop();
    workerThread.quit();
    workerThread.wait();
    delete ui;
}

void MainWindow::updateTimerInterval(double val)
{
    pollTimer->setInterval(static_cast<int>(val * 1000));
}

void MainWindow::appendLog(const QString &msg)
{
    ui->listWidgetLog->addItem(msg);
    ui->listWidgetLog->scrollToBottom();
}

void MainWindow::handleWorkerFinished()
{
    ui->btnStart->setEnabled(true);
    ui->btnStop->setEnabled(false);
    ui->progressBar->setValue(0);
    appendLog("=== ЗАВЕРШЕНО ===");
}

void MainWindow::on_btnBrowseOutput_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Выберите папку для сохранения");
    if (!dir.isEmpty()) {
        ui->lineEditOutput_2->setText(dir);
        appendLog("Выбрана папка: " + dir);
    }
}

void MainWindow::startWorker()
{
    QString maskText = ui->lineEditMask->text();
    QString outputText = ui->lineEditOutput_2->text();  // ТОЛЬКО _2

    if (maskText.isEmpty() || outputText.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Укажите маску файлов и папку вывода.");
        return;
    }

    worker->setParams(
        maskText,
        outputText,
        ui->checkBoxDelete->isChecked(),
        ui->comboBoxConflict->currentIndex(),
        currentKey
        );

    appendLog("Маска: " + maskText);
    appendLog("Вывод: " + outputText);
}

void MainWindow::on_btnSetKey_clicked()
{
    bool ok;
    QString text = QInputDialog::getText(this, "Ввод ключа XOR",
                                         "Введите 8 байт в HEX (например: 01 02 03 04 05 06 07 08):",
                                         QLineEdit::Normal,
                                         currentKey.toHex(' '), &ok);
    if (ok && !text.isEmpty()) {
        QByteArray newKey = QByteArray::fromHex(text.remove(' ').toLatin1());
        if (newKey.size() != 8) {
            QMessageBox::warning(this, "Ошибка", "Ключ должен быть ровно 8 байт.");
            return;
        }
        currentKey = newKey;
        ui->lineEditKey->setText(currentKey.toHex(' '));
        appendLog("Ключ установлен: " + currentKey.toHex(' '));
    }
}

void MainWindow::on_btnStart_clicked()
{
    startWorker();
    QMetaObject::invokeMethod(worker, "processSingleScan", Qt::QueuedConnection);
}

void MainWindow::on_btnStop_clicked()
{
    worker->requestStop();
    pollTimer->stop();
    appendLog("Отправлен сигнал остановки...");
}

void MainWindow::on_checkBoxTimer_stateChanged(int arg1)
{
    if (arg1 == Qt::Checked) {
        startWorker();
        pollTimer->start();
        ui->btnStart->setEnabled(false);
        appendLog("Режим таймера активирован.");
    } else {
        pollTimer->stop();
        ui->btnStart->setEnabled(true);
        appendLog("Режим таймера отключен.");
    }
}