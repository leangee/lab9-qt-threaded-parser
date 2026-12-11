#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>

class QThread;
class FileParser;
class QProgressBar;
class QLabel;
class QTextEdit;
class QPushButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void chooseFile();
    void startParsing();
    void showResult(qint64 totalWords, const QMap<QString, qint64> &topWords);
    void showError(const QString &message);

private:
    void stopWorker();

    QThread *m_thread = nullptr;
    FileParser *m_parser = nullptr;
    QString m_filePath;
    QProgressBar *m_progress = nullptr;
    QLabel *m_fileLabel = nullptr;
    QLabel *m_status = nullptr;
    QTextEdit *m_result = nullptr;
    QPushButton *m_startButton = nullptr;
};

#endif
