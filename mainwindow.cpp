#include "mainwindow.h"
#include "parser.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QMetaObject>
#include <QMetaType>
#include <QProgressBar>
#include <QPushButton>
#include <QTextEdit>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    qRegisterMetaType<QMap<QString, qint64>>("QMap<QString,qint64>");
    setWindowTitle("Фоновый парсер текста");
    resize(620, 480);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    auto *buttons = new QHBoxLayout;
    auto *chooseButton = new QPushButton("Выбрать файл", central);
    m_startButton = new QPushButton("Начать обработку", central);
    buttons->addWidget(chooseButton);
    buttons->addWidget(m_startButton);
    layout->addLayout(buttons);

    m_fileLabel = new QLabel("Файл не выбран", central);
    m_fileLabel->setWordWrap(true);
    layout->addWidget(m_fileLabel);

    m_progress = new QProgressBar(central);
    m_progress->setRange(0, 100);
    layout->addWidget(m_progress);

    m_status = new QLabel("Ожидание", central);
    layout->addWidget(m_status);

    m_result = new QTextEdit(central);
    m_result->setReadOnly(true);
    layout->addWidget(m_result, 1);
    setCentralWidget(central);

    connect(chooseButton, &QPushButton::clicked, this, &MainWindow::chooseFile);
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::startParsing);
}

MainWindow::~MainWindow()
{
    stopWorker();
}

void MainWindow::chooseFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Выберите текстовый файл", QString(),
        "Текстовые файлы (*.txt *.log *.md);;Все файлы (*)");
    if (path.isEmpty()) return;
    m_filePath = path;
    m_fileLabel->setText(QFileInfo(path).fileName() +
                         QString(" (%1 МБ)").arg(QFileInfo(path).size() / 1024.0 / 1024.0, 0, 'f', 2));
    m_result->clear();
}

void MainWindow::startParsing()
{
    if (m_filePath.isEmpty()) {
        QMessageBox::warning(this, "Нет файла", "Сначала выберите текстовый файл.");
        return;
    }
    if (m_thread) return;

    m_thread = new QThread(this);
    m_parser = new FileParser;
    m_parser->moveToThread(m_thread);

    connect(m_thread, &QThread::started, this, [this]() {
        QMetaObject::invokeMethod(m_parser, "parseFile", Qt::QueuedConnection,
                                  Q_ARG(QString, m_filePath));
    });
    connect(m_parser, &FileParser::progressChanged,
            m_progress, &QProgressBar::setValue, Qt::QueuedConnection);
    connect(m_parser, &FileParser::finished,
            this, &MainWindow::showResult, Qt::QueuedConnection);
    connect(m_parser, &FileParser::errorOccurred,
            this, &MainWindow::showError, Qt::QueuedConnection);
    connect(m_parser, &FileParser::finished, m_thread, &QThread::quit);
    connect(m_parser, &FileParser::errorOccurred, m_thread, &QThread::quit);
    connect(m_thread, &QThread::finished, m_parser, &QObject::deleteLater);
    connect(m_thread, &QThread::finished, this, [this]() {
        m_thread->deleteLater();
        m_thread = nullptr;
        m_parser = nullptr;
        m_startButton->setEnabled(true);
    });

    m_progress->setValue(0);
    m_status->setText("Идёт обработка в отдельном потоке...");
    m_result->clear();
    m_startButton->setEnabled(false);
    m_thread->start();
}

void MainWindow::showResult(qint64 totalWords, const QMap<QString, qint64> &topWords)
{
    m_status->setText(QString("Готово. Всего слов: %1").arg(totalWords));
    QString output = "Часто встречающиеся слова:\n";
    for (auto it = topWords.cbegin(); it != topWords.cend(); ++it)
        output += QString("%1 — %2\n").arg(it.key()).arg(it.value());
    m_result->setPlainText(output);
}

void MainWindow::showError(const QString &message)
{
    m_status->setText(message);
    QMessageBox::warning(this, "Ошибка обработки", message);
}

void MainWindow::stopWorker()
{
    if (!m_thread) return;
    if (m_parser) m_parser->requestStop();
    m_thread->quit();
    m_thread->wait();
    m_thread = nullptr;
    m_parser = nullptr;
}
