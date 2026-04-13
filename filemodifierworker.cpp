#include "filemodifierworker.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDataStream>
#include <QRegularExpression>

FileModifierWorker::FileModifierWorker(QObject *parent)
    : QObject(parent)
    , m_stopFlag(0)
    , m_deleteSource(false)
    , m_conflictAction(0)
{
}

FileModifierWorker::~FileModifierWorker()
{
    requestStop();
}

void FileModifierWorker::setParams(const QString &mask, const QString &outPath,
                                   bool deleteSource, int conflictAction,
                                   const QByteArray &key8Bytes)
{
    m_mask = mask;
    m_outputPath = outPath;
    m_deleteSource = deleteSource;
    m_conflictAction = conflictAction;
    m_xorKey = key8Bytes;
}

void FileModifierWorker::requestStop()
{
    m_stopFlag = 1;
}

void FileModifierWorker::processSingleScan()
{
    emit processingStarted();
    m_stopFlag = 0;

    QFileInfo fileInfo(m_mask);
    QDir dir = fileInfo.absoluteDir();
    QString nameFilter = fileInfo.fileName();

    emit logMessage(QString("Поиск в папке: %1").arg(dir.absolutePath()));
    emit logMessage(QString("Маска: %1").arg(nameFilter));

    if (!dir.exists()) {
        emit logMessage(QString("ОШИБКА: Папка не существует -> %1").arg(dir.absolutePath()));
        emit processingFinished();
        return;
    }

    QStringList filters;
    if (nameFilter.contains(';') || nameFilter.contains(' ')) {
        // Разделяем по пробелам или точке с запятой
        filters = nameFilter.split(QRegularExpression("[\\s;]+"), Qt::SkipEmptyParts);
    } else {
        filters << nameFilter;
    }

    if (filters.isEmpty()) {
        filters << "*";
    }

    emit logMessage(QString("Фильтры: %1").arg(filters.join(", ")));

    QStringList files = dir.entryList(filters, QDir::Files);

    QStringList filteredFiles;
    for (const QString& file : files) {
        if (file == "CMakeLists.txt" || file.endsWith(".pro") || file.endsWith(".user") || file.endsWith(".autogen")) {
            emit logMessage(QString("Пропущен служебный файл: %1").arg(file));
            continue;
        }
        filteredFiles << file;
    }

    if (filteredFiles.isEmpty()) {
        emit logMessage("Нет файлов для обработки.");
        emit processingFinished();
        return;
    }

    emit logMessage(QString("Найдено файлов: %1").arg(filteredFiles.count()));
    emit progressRange(0, filteredFiles.count());

    int processedCount = 0;
    for (const QString& file : filteredFiles) {
        if (m_stopFlag) {
            emit logMessage("Обработка прервана пользователем.");
            break;
        }

        QString fullPath = dir.absoluteFilePath(file);
        emit logMessage(QString("Обработка: %1").arg(file));
        modifyFile(fullPath);

        processedCount++;
        emit progressValue(processedCount);
    }

    emit logMessage("Сканирование завершено.");
    emit processingFinished();
}

void FileModifierWorker::processTimerScan()
{
    processSingleScan();
}

void FileModifierWorker::modifyFile(const QString &filePath)
{
    QFile inFile(filePath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        emit logMessage(QString("  Ошибка открытия входного файла: %1").arg(inFile.errorString()));
        return;
    }

    QString outFilePath = generateOutputFileName(filePath);

    QDir outDir(m_outputPath);
    if (!outDir.exists()) {
        outDir.mkpath(".");
        emit logMessage(QString("  Создана папка: %1").arg(m_outputPath));
    }

    QFile outFile(outFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        emit logMessage(QString("  Ошибка создания выходного файла: %1").arg(outFile.errorString()));
        inFile.close();
        return;
    }

    const qint64 bufferSize = 1024 * 1024; // 1 МБ
    QByteArray buffer;

    const char* keyData = m_xorKey.constData();
    const int keySize = m_xorKey.size();

    qint64 totalBytes = 0;

    while (!inFile.atEnd()) {
        if (m_stopFlag) {
            inFile.close();
            outFile.close();
            outFile.remove();
            emit logMessage("  Прервано");
            return;
        }

        buffer = inFile.read(bufferSize);
        char* data = buffer.data();
        qint64 len = buffer.size();

        for (qint64 i = 0; i < len; ++i) {
            data[i] = data[i] ^ keyData[i % keySize];
        }

        outFile.write(buffer);
        totalBytes += len;
    }

    inFile.close();
    outFile.close();

    emit logMessage(QString("  Обработано байт: %1").arg(totalBytes));

    if (m_deleteSource) {
        QFile::remove(filePath);
        emit logMessage(QString("  Исходный файл удален."));
    }

    emit logMessage(QString("  Сохранено как: %1").arg(QFileInfo(outFilePath).fileName()));
}

QString FileModifierWorker::generateOutputFileName(const QString &originalFilePath)
{
    QFileInfo info(originalFilePath);
    QString baseName = info.completeBaseName();
    QString suffix = info.suffix();

    QString candidate = QDir(m_outputPath).absoluteFilePath(info.fileName());

    if (m_conflictAction == 0) {
        return candidate;
    } else {
        int counter = 1;
        while (QFile::exists(candidate)) {
            QString newName = QString("%1 (%2)").arg(baseName).arg(counter);
            if (!suffix.isEmpty()) {
                newName += "." + suffix;
            }
            candidate = QDir(m_outputPath).absoluteFilePath(newName);
            counter++;
        }
        return candidate;
    }
}