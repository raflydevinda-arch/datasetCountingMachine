// mainwindow.h - the window. Three tabs: Data & Peaks, GCD, Benchmark.
#pragma once
#include <QMainWindow>
#include <vector>
#include "core.h"

class QLineEdit;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QTableWidget;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QChart;
class QChartView;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();

private slots:                       // each button calls one of these functions
    void onBrowse();
    void onReadColumns();
    void onLoad();
    void onFindPeaks();
    void onCalculateGcd();
    void onTryNumbers();
    void onRunBenchmark();
    void onSaveBenchmark();

private:
    QWidget* buildDataTab();
    QWidget* buildGcdTab();
    QWidget* buildBenchTab();
    void showDailyChart();
    QChart* makeBenchChart(const QString& title, const QString& xTitle,
                           const std::vector<BenchRow>& rows, bool logX);

    PeakAnalyzer analyzer;           // all data lives here (linked lists + arrays)
    std::vector<BenchRow> benchA, benchB, benchC;

    // --- tab 1
    QLineEdit* fileEdit;
    QComboBox *dateCombo, *valueCombo, *aggCombo;
    QPushButton *loadButton, *peakButton;
    QSpinBox* windowSpin;
    QDoubleSpinBox* percentSpin;
    QLabel *dataStatus, *peakStatus;
    QTableWidget* peakTable;
    QChartView* dailyView;
    // --- tab 2
    QPushButton* gcdButton;
    QPlainTextEdit* gcdOutput;
    QLineEdit *numAEdit, *numBEdit;
    QLabel* numResult;
    // --- tab 3
    QPushButton *benchButton, *saveButton;
    QLabel* benchStatus;
    QChartView *viewA, *viewB, *viewC;
};
