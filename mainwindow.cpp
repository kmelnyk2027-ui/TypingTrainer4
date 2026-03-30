#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QRandomGenerator>
#include <QCoreApplication>
#include <QStatusBar>
#include <QPushButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , lineIndex(0)
    , charIndex(0)
    , errorHighlight(false)
{
    ui->setupUi(this);

    QList<QPushButton*> allKeys = ui->keyboardWidget->findChildren<QPushButton*>();
    for (QPushButton *btn : allKeys) {
        btn->setCheckable(true);
        btn->setAutoExclusive(false);
    }

    connect(ui->startButton, &QPushButton::clicked, this, &MainWindow::onStartTraining);
    connect(ui->restartButton, &QPushButton::clicked, this, &MainWindow::onRestartTraining);
    connect(ui->returnButton, &QPushButton::clicked, this, &MainWindow::onReturnToMain);
    connect(ui->restartButtonResults, &QPushButton::clicked, this, &MainWindow::onRestartTraining);
    connect(ui->returnButtonResults, &QPushButton::clicked, this, &MainWindow::onReturnToMain);
    connect(ui->lessonCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLessonSelected);
    connect(ui->randomButton, &QPushButton::clicked, this, &MainWindow::onRandomLesson);
    connect(ui->reloadButton, &QPushButton::clicked, this, &MainWindow::onReloadLessons);
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::onExit);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::onAbout);

    scanLessons();
    ui->stackedWidget->setCurrentIndex(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (ui->stackedWidget->currentIndex() != 1) {
        QMainWindow::keyPressEvent(event);
        return;
    }

    if (lines.isEmpty()) return;

    QString text = event->text();

    if (!text.isEmpty()) {
        processCharacter(text[0]);
    } else {
        int key = event->key();
        if (key == Qt::Key_Backspace) {
            moveBackward();
        } else if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            if (charIndex == lines[lineIndex].size()) {
                moveToNextLine();
            }
        }
    }

    updateTrainingDisplay();
    if (!text.isEmpty()) {
        highlightVirtualKey(text);
    }
}

bool MainWindow::processCharacter(QChar typedChar)
{
    if (lineIndex >= lines.size()) return false;

    QString currentLine = lines[lineIndex];
    if (charIndex >= currentLine.size()) {
        moveToNextLine();
        return false;
    }

    QChar expected = currentLine[charIndex];

    if (typedChar.toLower() == expected.toLower()) {
        if (errorHighlight) errorHighlight = false;
        moveForward();
        return true;
    } else {
        errorHighlight = true;
        return false;
    }
}

void MainWindow::moveForward()
{
    if (lineIndex >= lines.size()) return;

    int lineLen = lines[lineIndex].size();
    if (charIndex < lineLen) {
        charIndex++;
        if (charIndex == lineLen && lineIndex + 1 < lines.size()) {
            lineIndex++;
            charIndex = 0;
        }
    }
}

void MainWindow::moveBackward()
{
    if (lineIndex == 0 && charIndex == 0) return;

    if (charIndex > 0) {
        charIndex--;
    } else {
        if (lineIndex > 0) {
            lineIndex--;
            charIndex = lines[lineIndex].size();
        }
    }
    errorHighlight = false;
}

void MainWindow::moveToNextLine()
{
    if (lineIndex + 1 < lines.size()) {
        lineIndex++;
        charIndex = 0;
        errorHighlight = false;
    } else {
        QMessageBox::information(this, tr("Finished"), tr("You have completed the lesson!"));
    }
}

void MainWindow::updateTrainingDisplay()
{
    if (lines.isEmpty()) {
        ui->previousLineLabel->setText(tr("No lines"));
        ui->currentLineLabel->clear();
        ui->passedLabel->clear();
        ui->remainingLabel->clear();
        return;
    }

    int prevIndex = lineIndex - 1;
    if (prevIndex >= 0 && prevIndex < lines.size()) {
        ui->previousLineLabel->setText(lines[prevIndex]);
    } else {
        ui->previousLineLabel->setText(tr("(no previous line)"));
    }

    ui->currentLineLabel->setText(buildHighlightedLine());

    QString currentLine = lines[lineIndex];
    QString passed = currentLine.left(charIndex);
    QString remaining = currentLine.mid(charIndex);
    ui->passedLabel->setText(passed);
    ui->remainingLabel->setText(remaining);
}

QString MainWindow::buildHighlightedLine() const
{
    if (lines.isEmpty()) return QString();
    QString currentLine = lines[lineIndex];
    if (charIndex > currentLine.size()) return currentLine.toHtmlEscaped();

    QString pre = currentLine.left(charIndex);
    QString cur = (charIndex < currentLine.size()) ? currentLine.mid(charIndex, 1) : "";
    QString post = (charIndex + 1 < currentLine.size()) ? currentLine.mid(charIndex + 1) : "";

    QString html;
    html += "<span style='background-color:#c8e6c9;'>" + pre.toHtmlEscaped() + "</span>";
    if (errorHighlight) {
        html += "<span style='background-color:#ffcdd2; font-weight:bold;'>" + cur.toHtmlEscaped() + "</span>";
    } else {
        html += "<span style='background-color:#fff9c4; font-weight:bold;'>" + cur.toHtmlEscaped() + "</span>";
    }
    html += post.toHtmlEscaped();
    return html;
}

void MainWindow::highlightVirtualKey(const QString &text)
{
    clearVirtualKeyHighlight();

    QPushButton *btn = nullptr;

    if (text == " ") {
        btn = ui->keyboardWidget->findChild<QPushButton*>("keySpace");
        if (!btn) btn = findButtonByText("Space");
    } else if (text == "\b") {
        btn = ui->keyboardWidget->findChild<QPushButton*>("keyBackspace");
        if (!btn) btn = findButtonByText("⌫");
    } else {
        QString upper = text.toUpper();
        if (upper.length() == 1 && upper[0].isLetter()) {
            btn = ui->keyboardWidget->findChild<QPushButton*>("key" + upper);
            if (!btn) btn = findButtonByText(upper);
        }
    }

    if (btn) {
        btn->setChecked(true);
    }
}

QPushButton* MainWindow::findButtonByText(const QString &text)
{
    QList<QPushButton*> btns = ui->keyboardWidget->findChildren<QPushButton*>();
    for (QPushButton *b : btns) {
        if (b->text() == text) {
            return b;
        }
    }
    return nullptr;
}

void MainWindow::clearVirtualKeyHighlight()
{
    QList<QPushButton*> allButtons = ui->keyboardWidget->findChildren<QPushButton*>();
    for (QPushButton *b : allButtons) {
        b->setChecked(false);
    }
}

QStringList MainWindow::findLessonFiles()
{
    QString primaryPath = "C:/Users/karin/Documents/TypingTrainer4/lessons";
    QDir lessonsDir(primaryPath);
    if (lessonsDir.exists()) {
        QStringList filters;
        filters << "*.txt";
        QStringList fileNames = lessonsDir.entryList(filters, QDir::Files);
        if (!fileNames.isEmpty()) {
            QStringList fullPaths;
            for (const QString &fileName : fileNames) {
                fullPaths << lessonsDir.filePath(fileName);
            }
            return fullPaths;
        }
    }

    QStringList lessonsDirCandidates;
    lessonsDirCandidates << QCoreApplication::applicationDirPath() + "/lessons";
    lessonsDirCandidates << QDir::currentPath() + "/lessons";
    lessonsDirCandidates << QCoreApplication::applicationDirPath() + "/../lessons";
    lessonsDirCandidates << QDir::currentPath() + "/../lessons";

    for (const QString &candidate : lessonsDirCandidates) {
        QString normalized = QDir::cleanPath(candidate);
        if (QDir(normalized).exists()) {
            lessonsDir = QDir(normalized);
            break;
        }
    }

    if (lessonsDir.path().isEmpty()) {
        return QStringList();
    }

    QStringList filters;
    filters << "*.txt";
    QStringList fileNames = lessonsDir.entryList(filters, QDir::Files);

    QStringList fullPaths;
    for (const QString &fileName : fileNames) {
        fullPaths << lessonsDir.filePath(fileName);
    }
    return fullPaths;
}

void MainWindow::scanLessons()
{
    QStringList files = findLessonFiles();
    if (files.isEmpty()) {
        ui->lessonCombo->clear();
        ui->lessonCombo->setEnabled(false);
        ui->startButton->setEnabled(false);
        ui->randomButton->setEnabled(false);
        ui->reloadButton->setEnabled(true);
        statusBar()->showMessage(tr("No lessons found. Check 'lessons' folder."), 3000);
        return;
    }

    updateComboBoxWithLessons(files);
    ui->lessonCombo->setEnabled(true);
    ui->startButton->setEnabled(true);
    ui->randomButton->setEnabled(true);
    ui->reloadButton->setEnabled(true);

    onLessonSelected(ui->lessonCombo->currentIndex());
}

void MainWindow::updateComboBoxWithLessons(const QStringList &filePaths)
{
    ui->lessonCombo->clear();
    for (const QString &path : filePaths) {
        QFileInfo fi(path);
        QString displayName = fi.baseName();
        ui->lessonCombo->addItem(displayName, path);
    }
}

void MainWindow::onLessonSelected(int index)
{
    if (index < 0) return;
    QString path = ui->lessonCombo->itemData(index).toString();
    if (path.isEmpty()) return;
    loadLessonFromFile(path);
}

bool MainWindow::loadLessonFromFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Error"),
                             tr("Cannot open lesson file:\n%1").arg(file.errorString()));
        return false;
    }

    QTextStream in(&file);
    QString text = in.readAll();
    file.close();

    if (text.startsWith(QChar(0xFEFF))) {
        text = text.mid(1);
    }
    while (!text.isEmpty() && text[0].isSpace()) {
        text.remove(0, 1);
    }

    text.replace("\r\n", "\n");
    fullText = text;
    lines = fullText.split('\n', Qt::SkipEmptyParts);
    resetPosition();
    return true;
}

void MainWindow::resetPosition()
{
    lineIndex = 0;
    charIndex = 0;
    errorHighlight = false;
    updateTrainingDisplay();
}

void MainWindow::onStartTraining()
{
    if (ui->lessonCombo->count() == 0) {
        QMessageBox::information(this, tr("No Lesson"), tr("Please load a lesson first."));
        return;
    }
    ui->stackedWidget->setCurrentIndex(1);
    updateTrainingDisplay();

    setFocusPolicy(Qt::StrongFocus);
    setFocus();
    activateWindow();

    ui->trainingPage->setFocusPolicy(Qt::NoFocus);
    ui->nextButton->setFocusPolicy(Qt::NoFocus);
    ui->restartButton->setFocusPolicy(Qt::NoFocus);
    ui->returnButton->setFocusPolicy(Qt::NoFocus);
}

void MainWindow::onRestartTraining()
{
    resetPosition();
    ui->stackedWidget->setCurrentIndex(1);
    updateTrainingDisplay();
    setFocus();
}

void MainWindow::onReturnToMain()
{
    ui->stackedWidget->setCurrentIndex(0);
    clearVirtualKeyHighlight();
}

void MainWindow::onRandomLesson()
{
    int count = ui->lessonCombo->count();
    if (count == 0) return;
    int randomIndex = QRandomGenerator::global()->bounded(count);
    ui->lessonCombo->setCurrentIndex(randomIndex);
}

void MainWindow::onReloadLessons()
{
    scanLessons();
    statusBar()->showMessage(tr("Lesson list reloaded."), 2000);
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, tr("About Typing Trainer"),
                       tr("Typing Trainer\nVersion 1.0\n\nA typing practice application."));
}
