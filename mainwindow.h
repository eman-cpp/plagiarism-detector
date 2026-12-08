#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QListWidget>
#include <QStackedWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QFileDialog>
#include <QMessageBox>
#include "detector_core.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onBrowseDoc1();
    void onBrowseDoc2();
    void onRunDetection();
    void onExportReport();
    void onClearAll();

private:
    PlagiarismDetector detector_;
    string lastGeneratedReport_;

    // UI Widgets
    QStackedWidget *mainStack_;
    QPushButton *btnNavDetector_;
    QPushButton *btnNavHistory_;
    QPushButton *btnNavAbout_;

    // Document Inputs
    QLineEdit *txtDoc1Path_;
    QLineEdit *txtDoc2Path_;
    QTextEdit *txtDoc1Content_;
    QTextEdit *txtDoc2Content_;

    // Results & Progress Bars
    QLabel *lblVerdictBadge_;
    QProgressBar *barJaccard_;
    QProgressBar *barCosine_;
    QProgressBar *barNGram_;
    QLabel *lblJaccardVal_;
    QLabel *lblCosineVal_;
    QLabel *lblNGramVal_;
    QListWidget *listCommonWords_;
    QListWidget *listHistory_;
    QLabel *lblTotalComparisons_;

    // Page Builders
    QWidget* createDetectorPage();
    QWidget* createHistoryPage();
    QWidget* createAboutPage();
    void setupSidebar();
    void updateHistoryDisplay();
};

#endif // MAINWINDOW_H
