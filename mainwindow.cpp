#include "mainwindow.h"
#include <QDir>
#include <QDesktopServices>
#include <QUrl>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("PlagGuard Studio — OOP Plagiarism Detection Suite");
    resize(1200, 780);
    setMinimumSize(1000, 680);

    setupSidebar();

    mainStack_ = new QStackedWidget(this);
    mainStack_->addWidget(createDetectorPage()); // 0
    mainStack_->addWidget(createHistoryPage());  // 1
    mainStack_->addWidget(createAboutPage());    // 2

    QHBoxLayout *root = new QHBoxLayout();
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(mainStack_, 1);

    QWidget *central = new QWidget(this);
    central->setLayout(root);
    setCentralWidget(central);
}

MainWindow::~MainWindow() {}

void MainWindow::setupSidebar() {
    // Navigation header buttons inside toolbar/topbar or switch
}

QWidget* MainWindow::createDetectorPage() {
    QWidget *page = new QWidget();
    page->setStyleSheet("background-color: #F8FAFC;");
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // Title Row
    QHBoxLayout *headerRow = new QHBoxLayout();
    QLabel *title = new QLabel("🔍 Plagiarism & Similarity Detector", page);
    title->setStyleSheet("font-size: 22px; font-weight: 800; color: #1E293B;");
    headerRow->addWidget(title);
    headerRow->addStretch();

    lblTotalComparisons_ = new QLabel("Comparisons Run: 0", page);
    lblTotalComparisons_->setStyleSheet("background: #E2E8F0; padding: 6px 14px; border-radius: 12px; font-weight: bold; color: #334155;");
    headerRow->addWidget(lblTotalComparisons_);
    layout->addLayout(headerRow);

    // Documents Input Row (2 Columns)
    QHBoxLayout *docsRow = new QHBoxLayout();
    docsRow->setSpacing(16);

    auto createDocBox = [this](const QString& title, QLineEdit*& pathEdit, QTextEdit*& textEdit, QPushButton*& browseBtn) {
        QFrame *box = new QFrame();
        box->setStyleSheet("background: white; border-radius: 10px; border: 1px solid #CBD5E1;");
        QVBoxLayout *bLayout = new QVBoxLayout(box);
        bLayout->setContentsMargins(14, 14, 14, 14);

        QLabel *lbl = new QLabel(title, box);
        lbl->setStyleSheet("font-weight: 700; color: #1E293B; font-size: 14px; border: none;");
        bLayout->addWidget(lbl);

        QHBoxLayout *fileRow = new QHBoxLayout();
        pathEdit = new QLineEdit(box);
        pathEdit->setPlaceholderText("Direct text or select file...");
        pathEdit->setStyleSheet("QLineEdit { padding: 8px; border: 1px solid #E2E8F0; border-radius: 6px; }");
        browseBtn = new QPushButton("📂 Browse", box);
        browseBtn->setStyleSheet("background: #0284C7; color: white; font-weight: bold; padding: 8px 14px; border-radius: 6px; border: none;");
        browseBtn->setCursor(Qt::PointingHandCursor);
        fileRow->addWidget(pathEdit, 1);
        fileRow->addWidget(browseBtn);
        bLayout->addLayout(fileRow);

        textEdit = new QTextEdit(box);
        textEdit->setPlaceholderText("Paste or type document text here...");
        textEdit->setStyleSheet("QTextEdit { border: 1px solid #E2E8F0; border-radius: 6px; padding: 8px; font-family: 'Consolas', monospace; font-size: 13px; }");
        bLayout->addWidget(textEdit);

        return box;
    };

    QPushButton *btnBrowse1, *btnBrowse2;
    docsRow->addWidget(createDocBox("📄 Document A (Source)", txtDoc1Path_, txtDoc1Content_, btnBrowse1));
    docsRow->addWidget(createDocBox("📄 Document B (Suspicious)", txtDoc2Path_, txtDoc2Content_, btnBrowse2));
    layout->addLayout(docsRow, 1);

    connect(btnBrowse1, &QPushButton::clicked, this, &MainWindow::onBrowseDoc1);
    connect(btnBrowse2, &QPushButton::clicked, this, &MainWindow::onBrowseDoc2);

    // Controls Row
    QHBoxLayout *ctrlRow = new QHBoxLayout();
    QPushButton *btnRun = new QPushButton("🚀 Run Plagiarism Check", page);
    btnRun->setStyleSheet("background: #2563EB; color: white; font-size: 15px; font-weight: 800; padding: 12px 28px; border-radius: 8px; border: none;");
    btnRun->setCursor(Qt::PointingHandCursor);

    QPushButton *btnExport = new QPushButton("💾 Export Report", page);
    btnExport->setStyleSheet("background: #10B981; color: white; font-size: 14px; font-weight: bold; padding: 12px 20px; border-radius: 8px; border: none;");
    btnExport->setCursor(Qt::PointingHandCursor);

    QPushButton *btnClear = new QPushButton("🗑️ Clear", page);
    btnClear->setStyleSheet("background: #EF4444; color: white; font-size: 14px; font-weight: bold; padding: 12px 20px; border-radius: 8px; border: none;");
    btnClear->setCursor(Qt::PointingHandCursor);

    ctrlRow->addWidget(btnRun);
    ctrlRow->addWidget(btnExport);
    ctrlRow->addWidget(btnClear);
    ctrlRow->addStretch();
    layout->addLayout(ctrlRow);

    connect(btnRun, &QPushButton::clicked, this, &MainWindow::onRunDetection);
    connect(btnExport, &QPushButton::clicked, this, &MainWindow::onExportReport);
    connect(btnClear, &QPushButton::clicked, this, &MainWindow::onClearAll);

    // Results Panel
    QFrame *resultFrame = new QFrame(page);
    resultFrame->setStyleSheet("background: white; border-radius: 10px; border: 1px solid #CBD5E1; padding: 10px;");
    QHBoxLayout *resLayout = new QHBoxLayout(resultFrame);

    // Left Scores
    QVBoxLayout *scoresLayout = new QVBoxLayout();
    lblVerdictBadge_ = new QLabel("VERDICT: WAITING FOR INPUT", resultFrame);
    lblVerdictBadge_->setStyleSheet("background: #E2E8F0; color: #475569; font-size: 15px; font-weight: 800; padding: 8px 16px; border-radius: 6px;");
    scoresLayout->addWidget(lblVerdictBadge_);

    auto makeMetricRow = [](const QString& name, QProgressBar*& bar, QLabel*& valLabel) {
        QHBoxLayout *row = new QHBoxLayout();
        QLabel *lbl = new QLabel(name);
        lbl->setFixedWidth(130);
        lbl->setStyleSheet("font-weight: 600; color: #334155;");
        bar = new QProgressBar();
        bar->setRange(0, 100);
        bar->setValue(0);
        bar->setStyleSheet("QProgressBar { border: 1px solid #CBD5E1; border-radius: 5px; text-align: center; height: 18px; }"
                           "QProgressBar::chunk { background-color: #3B82F6; border-radius: 5px; }");
        valLabel = new QLabel("0.0%");
        valLabel->setFixedWidth(50);
        valLabel->setStyleSheet("font-weight: bold; color: #1E293B;");
        row->addWidget(lbl);
        row->addWidget(bar, 1);
        row->addWidget(valLabel);
        return row;
    };

    scoresLayout->addLayout(makeMetricRow("Jaccard Index:", barJaccard_, lblJaccardVal_));
    scoresLayout->addLayout(makeMetricRow("Cosine Similarity:", barCosine_, lblCosineVal_));
    scoresLayout->addLayout(makeMetricRow("3-Word N-Gram:", barNGram_, lblNGramVal_));
    resLayout->addLayout(scoresLayout, 2);

    // Right Common Words
    QVBoxLayout *wordsLayout = new QVBoxLayout();
    QLabel *wLabel = new QLabel("Overlapping Words Detected:", resultFrame);
    wLabel->setStyleSheet("font-weight: bold; color: #334155;");
    listCommonWords_ = new QListWidget(resultFrame);
    listCommonWords_->setStyleSheet("border: 1px solid #E2E8F0; border-radius: 6px; font-size: 12px;");
    wordsLayout->addWidget(wLabel);
    wordsLayout->addWidget(listCommonWords_);
    resLayout->addLayout(wordsLayout, 1);

    layout->addWidget(resultFrame);
    return page;
}

QWidget* MainWindow::createHistoryPage() {
    QWidget *page = new QWidget();
    return page;
}

QWidget* MainWindow::createAboutPage() {
    QWidget *page = new QWidget();
    return page;
}

void MainWindow::onBrowseDoc1() {
    QString file = QFileDialog::getOpenFileName(this, "Select Document 1", "", "Text Files (*.txt);;All Files (*.*)");
    if (!file.isEmpty()) {
        txtDoc1Path_->setText(file);
        try {
            txtDoc1Content_->setText(QString::fromStdString(readFileContent(file.toStdString())));
        } catch (const exception& e) {
            QMessageBox::warning(this, "Error", e.what());
        }
    }
}

void MainWindow::onBrowseDoc2() {
    QString file = QFileDialog::getOpenFileName(this, "Select Document 2", "", "Text Files (*.txt);;All Files (*.*)");
    if (!file.isEmpty()) {
        txtDoc2Path_->setText(file);
        try {
            txtDoc2Content_->setText(QString::fromStdString(readFileContent(file.toStdString())));
        } catch (const exception& e) {
            QMessageBox::warning(this, "Error", e.what());
        }
    }
}

void MainWindow::onRunDetection() {
    QString text1 = txtDoc1Content_->toPlainText().trimmed();
    QString text2 = txtDoc2Content_->toPlainText().trimmed();

    if (text1.isEmpty() || text2.isEmpty()) {
        QMessageBox::warning(this, "Missing Input", "⚠️ Please enter text or load files in BOTH documents!");
        return;
    }

    QString name1 = txtDoc1Path_->text().isEmpty() ? "Document_1.txt" : QFileInfo(txtDoc1Path_->text()).fileName();
    QString name2 = txtDoc2Path_->text().isEmpty() ? "Document_2.txt" : QFileInfo(txtDoc2Path_->text()).fileName();

    Document doc1(name1.toStdString(), text1.toStdString());
    Document doc2(name2.toStdString(), text2.toStdString());

    vector<pair<string, double>> scores;
    detector_.compare(doc1, doc2, scores, lastGeneratedReport_);

    // Update Progress Bars
    double jaccard = scores[0].second;
    double cosine  = scores[1].second;
    double ngram   = scores[2].second;
    double avg     = (jaccard + cosine + ngram) / 3.0;

    barJaccard_->setValue((int)jaccard);
    lblJaccardVal_->setText(QString::number(jaccard, 'f', 1) + "%");

    barCosine_->setValue((int)cosine);
    lblCosineVal_->setText(QString::number(cosine, 'f', 1) + "%");

    barNGram_->setValue((int)ngram);
    lblNGramVal_->setText(QString::number(ngram, 'f', 1) + "%");

    // Verdict Color Formatting
    if (avg >= 70.0) {
        lblVerdictBadge_->setText(QString("⚠️ HIGH SIMILARITY (PLAGIARISM DETECTED): %1%").arg(QString::number(avg, 'f', 1)));
        lblVerdictBadge_->setStyleSheet("background: #FEE2E2; color: #DC2626; font-size: 14px; font-weight: 800; padding: 8px 16px; border-radius: 6px; border: 1px solid #EF4444;");
    } else if (avg >= 30.0) {
        lblVerdictBadge_->setText(QString("⚠️ MODERATE SIMILARITY (SOME MATCHES): %1%").arg(QString::number(avg, 'f', 1)));
        lblVerdictBadge_->setStyleSheet("background: #FEF3C7; color: #D97706; font-size: 14px; font-weight: 800; padding: 8px 16px; border-radius: 6px; border: 1px solid #F59E0B;");
    } else {
        lblVerdictBadge_->setText(QString("✅ ORIGINAL CONTENT (SAFE): %1%").arg(QString::number(avg, 'f', 1)));
        lblVerdictBadge_->setStyleSheet("background: #DCFCE7; color: #16A34A; font-size: 14px; font-weight: 800; padding: 8px 16px; border-radius: 6px; border: 1px solid #22C55E;");
    }

    // Overlapping words
    listCommonWords_->clear();
    auto matches = PlagiarismDetector::matchingPhrases(text1.toStdString(), text2.toStdString());
    for (const auto& w : matches) {
        listCommonWords_->addItem(QString::fromStdString(w));
    }

    lblTotalComparisons_->setText("Comparisons Run: " + QString::number(DetectorInspector::getCount()));
}

void MainWindow::onExportReport() {
    if (lastGeneratedReport_.empty()) {
        QMessageBox::information(this, "No Report", "Please run a similarity check first!");
        return;
    }

    QString savePath = QFileDialog::getSaveFileName(this, "Save Report", "plagiarism_report.txt", "Text Files (*.txt)");
    if (!savePath.isEmpty()) {
        try {
            detector_.saveReport(savePath.toStdString(), lastGeneratedReport_);
            QMessageBox::information(this, "Success", "✅ Plagiarism report saved successfully!\n" + savePath);
            QDesktopServices::openUrl(QUrl::fromLocalFile(savePath));
        } catch (const exception& e) {
            QMessageBox::critical(this, "Error", e.what());
        }
    }
}

void MainWindow::onClearAll() {
    txtDoc1Path_->clear();
    txtDoc2Path_->clear();
    txtDoc1Content_->clear();
    txtDoc2Content_->clear();
    barJaccard_->setValue(0);
    barCosine_->setValue(0);
    barNGram_->setValue(0);
    lblJaccardVal_->setText("0.0%");
    lblCosineVal_->setText("0.0%");
    lblNGramVal_->setText("0.0%");
    listCommonWords_->clear();
    lblVerdictBadge_->setText("VERDICT: WAITING FOR INPUT");
    lblVerdictBadge_->setStyleSheet("background: #E2E8F0; color: #475569; font-size: 15px; font-weight: 800; padding: 8px 16px; border-radius: 6px;");
}
