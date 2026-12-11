#include "parser.h"

#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QTextStream>

FileParser::FileParser(QObject *parent) : QObject(parent) {}

void FileParser::requestStop()
{
    m_stop.store(true);
}

void FileParser::parseFile(const QString &filePath)
{
    m_stop.store(false);
    QFile file(filePath);
    if (!file.exists()) {
        emit errorOccurred("Файл не найден: " + filePath);
        return;
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred("Не удалось открыть файл: " + file.errorString());
        return;
    }

    const qint64 fileSize = qMax<qint64>(1, file.size());
    QMap<QString, qint64> frequencies;
    qint64 words = 0;
    const QRegularExpression wordPattern(QStringLiteral("[\\p{L}\\p{N}_'-]+"));

    while (!file.atEnd()) {
        if (m_stop.load()) {
            emit errorOccurred("Обработка остановлена.");
            return;
        }

        const QByteArray line = file.readLine();
        const QString text = QString::fromUtf8(line).toLower();
        auto it = wordPattern.globalMatch(text);
        while (it.hasNext()) {
            const QString word = it.next().captured();
            ++frequencies[word];
            ++words;
        }

        {
            QMutexLocker locker(&m_mutex);
            m_wordCount = words;
        }
        const int percent = int((100.0 * file.pos()) / fileSize);
        emit progressChanged(qBound(0, percent, 100));
    }

    QMap<QString, qint64> top;
    for (auto it = frequencies.cbegin(); it != frequencies.cend(); ++it) {
        if (top.size() < 20) {
            top.insert(it.key(), it.value());
        } else {
            auto smallest = top.begin();
            for (auto t = top.begin(); t != top.end(); ++t)
                if (t.value() < smallest.value()) smallest = t;
            if (it.value() > smallest.value()) {
                top.erase(smallest);
                top.insert(it.key(), it.value());
            }
        }
    }

    emit progressChanged(100);
    emit finished(words, top);
}
