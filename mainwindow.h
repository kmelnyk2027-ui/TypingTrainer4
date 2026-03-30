#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringList>
#include <QKeyEvent>
#include <QPushButton>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onLessonSelected(int index);
    void onStartTraining();
    void onRestartTraining();
    void onReturnToMain();
    void onRandomLesson();
    void onReloadLessons();
    void onExit();
    void onAbout();

private:
    Ui::MainWindow *ui;
    QString fullText;
    QStringList lines;
    int lineIndex;
    int charIndex;
    bool errorHighlight;

    void scanLessons();
    bool loadLessonFromFile(const QString &path);
    void resetPosition();
    void updateTrainingDisplay();
    void updateComboBoxWithLessons(const QStringList &filePaths);
    QStringList findLessonFiles();
    void highlightVirtualKey(const QString &text);
    void clearVirtualKeyHighlight();
    QPushButton* findButtonByText(const QString &text);
    bool processCharacter(QChar typedChar);
    void moveForward();
    void moveBackward();
    void moveToNextLine();
    QString buildHighlightedLine() const;
};

#endif
