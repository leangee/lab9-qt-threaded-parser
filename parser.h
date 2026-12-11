#ifndef PARSER_H
#define PARSER_H

#include <QObject>
#include <QMutex>
#include <QMap>
#include <QString>
#include <atomic>

class FileParser : public QObject
{
    Q_OBJECT
public:
    explicit FileParser(QObject *parent = nullptr);
    void requestStop();

public slots:
    void parseFile(const QString &filePath);

signals:
    void progressChanged(int value);
    void finished(qint64 totalWords, const QMap<QString, qint64> &topWords);
    void errorOccurred(const QString &message);

private:
    QMutex m_mutex;
    qint64 m_wordCount = 0;
    std::atomic_bool m_stop{false};
};

#endif
