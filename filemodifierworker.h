#ifndef FILEMODIFIERWORKER_H
#define FILEMODIFIERWORKER_H

#include <QObject>
#include <QAtomicInt>
#include <QByteArray>
#include <QString>

class FileModifierWorker : public QObject
{
    Q_OBJECT
public:
    explicit FileModifierWorker(QObject *parent = nullptr);
    ~FileModifierWorker();

    void setParams(const QString &mask, const QString &outPath, bool deleteSource,
                   int conflictAction, const QByteArray &key8Bytes);
    void requestStop();

public slots:
    void processSingleScan();
    void processTimerScan();

signals:
    void logMessage(const QString &message);
    void progressValue(int value);
    void progressRange(int min, int max);
    void processingFinished();
    void processingStarted();

private:
    void modifyFile(const QString &filePath);
    QString generateOutputFileName(const QString &originalFilePath);

    QAtomicInt m_stopFlag;

    QString m_mask;
    QString m_outputPath;
    bool m_deleteSource;
    int m_conflictAction;
    QByteArray m_xorKey;
};

#endif