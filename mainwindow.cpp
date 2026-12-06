#include "mainwindow.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLineSeries>
#include <QLogValueAxis>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScatterSeries>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextStream>
#include <QValueAxis>
#include <QVBoxLayout>
#include <algorithm>

// small helper: year + fraction of the year, used as x position in the daily chart
static double yearFraction(int y, int m, int d) {
    return y + (m - 1) / 12.0 + (d - 1) / 365.0;
}

// =====================================================================
//  Window layout
// =====================================================================
MainWindow::MainWindow() {
    setWindowTitle("GCD of Peak Intervals - Iterative vs Recursive Euclidean Algorithm");
    resize(1100, 720);

    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(buildDataTab(), "1. Data && Peaks");
    tabs->addTab(buildGcdTab(), "2. GCD");
    tabs->addTab(buildBenchTab(), "3. Benchmark");
    setCentralWidget(tabs);
    statusBar()->showMessage("Step 1: choose a CSV file.");
}

QWidget* MainWindow::buildDataTab() {
    QWidget* page = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(page);

    // ---- group: dataset
    QGroupBox* dataBox = new QGroupBox("Dataset");
    QGridLayout* g = new QGridLayout(dataBox);
    fileEdit = new QLineEdit;
    fileEdit->setPlaceholderText("Choose a CSV file (e.g. weatherHistory.csv)...");
    QPushButton* browse = new QPushButton("Browse...");
    dateCombo = new QComboBox;
    valueCombo = new QComboBox;
    aggCombo = new QComboBox;
    aggCombo->addItems({"Average per day", "Maximum per day", "Sum per day (e.g. rainfall)"});
    aggCombo->setCurrentIndex(1);
    loadButton = new QPushButton("Load data");
    dataStatus = new QLabel("No data loaded.");
    g->addWidget(new QLabel("File:"), 0, 0);       g->addWidget(fileEdit, 0, 1, 1, 4);   g->addWidget(browse, 0, 5);
    g->addWidget(new QLabel("Date column:"), 1, 0);  g->addWidget(dateCombo, 1, 1);
    g->addWidget(new QLabel("Value column:"), 1, 2); g->addWidget(valueCombo, 1, 3);
    g->addWidget(aggCombo, 1, 4);                    g->addWidget(loadButton, 1, 5);
    g->addWidget(dataStatus, 2, 0, 1, 6);
    main->addWidget(dataBox);

    // ---- group: peak settings
    QGroupBox* peakBox = new QGroupBox("Peak detection");
    QHBoxLayout* h = new QHBoxLayout(peakBox);
    windowSpin = new QSpinBox;
    windowSpin->setRange(1, 60); windowSpin->setValue(7); windowSpin->setSuffix(" days");
    percentSpin = new QDoubleSpinBox;
    percentSpin->setRange(0, 99.9); percentSpin->setValue(90); percentSpin->setSuffix(" %");
    peakButton = new QPushButton("Find peaks");
    peakStatus = new QLabel("");
    h->addWidget(new QLabel("A peak is the highest value within +-"));
    h->addWidget(windowSpin);
    h->addWidget(new QLabel("and at least percentile"));
    h->addWidget(percentSpin);
    h->addWidget(peakButton);
    h->addWidget(peakStatus, 1);
    main->addWidget(peakBox);

    // ---- results: table (left) + chart (right)
    peakTable = new QTableWidget(0, 4);
    peakTable->setHorizontalHeaderLabels({"No.", "Date", "Value", "Interval (days)"});
    peakTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    peakTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    peakTable->verticalHeader()->hide();
    dailyView = new QChartView(new QChart);
    dailyView->setRenderHint(QPainter::Antialiasing);
    QSplitter* split = new QSplitter;
    split->addWidget(peakTable);
    split->addWidget(dailyView);
    split->setSizes({400, 700});          // table on the left, chart gets more room
    main->addWidget(split, 1);

    loadButton->setEnabled(false);
    peakButton->setEnabled(false);
    connect(browse, &QPushButton::clicked, this, &MainWindow::onBrowse);
    connect(fileEdit, &QLineEdit::editingFinished, this, &MainWindow::onReadColumns);
    connect(loadButton, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(peakButton, &QPushButton::clicked, this, &MainWindow::onFindPeaks);
    return page;
}

QWidget* MainWindow::buildGcdTab() {
    QWidget* page = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(page);

    gcdButton = new QPushButton("Calculate GCD of the peak intervals (iterative and recursive)");
    gcdButton->setEnabled(false);
    gcdOutput = new QPlainTextEdit;
    gcdOutput->setReadOnly(true);
    gcdOutput->setPlainText("Find peaks in tab 1 first, then click the button above.");
    main->addWidget(gcdButton);
    main->addWidget(gcdOutput, 1);

    QGroupBox* box = new QGroupBox("Try the algorithms on two numbers");
    QHBoxLayout* h = new QHBoxLayout(box);
    numAEdit = new QLineEdit("1071");
    numBEdit = new QLineEdit("462");
    QPushButton* go = new QPushButton("Calculate");
    numResult = new QLabel("");
    h->addWidget(new QLabel("a ="));  h->addWidget(numAEdit);
    h->addWidget(new QLabel("b ="));  h->addWidget(numBEdit);
    h->addWidget(go);
    h->addWidget(numResult, 2);
    main->addWidget(box);

    connect(gcdButton, &QPushButton::clicked, this, &MainWindow::onCalculateGcd);
    connect(go, &QPushButton::clicked, this, &MainWindow::onTryNumbers);
    return page;
}

QWidget* MainWindow::buildBenchTab() {
    QWidget* page = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(page);

    QHBoxLayout* top = new QHBoxLayout;
    benchButton = new QPushButton("Run benchmark");
    saveButton = new QPushButton("Save results as CSV...");
    saveButton->setEnabled(false);
    benchStatus = new QLabel("Measures execution time of both algorithms. Takes a few seconds.");
    top->addWidget(benchButton);
    top->addWidget(saveButton);
    top->addWidget(benchStatus, 1);
    main->addLayout(top);

    viewA = new QChartView(new QChart);
    viewB = new QChartView(new QChart);
    viewC = new QChartView(new QChart);
    QGridLayout* grid = new QGridLayout;
    grid->addWidget(viewA, 0, 0);
    grid->addWidget(viewB, 0, 1);
    grid->addWidget(viewC, 1, 0, 1, 2);
    main->addLayout(grid, 1);

    connect(benchButton, &QPushButton::clicked, this, &MainWindow::onRunBenchmark);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::onSaveBenchmark);
    return page;
}

// =====================================================================
//  Tab 1: data and peaks
// =====================================================================
void MainWindow::onBrowse() {
    QString f = QFileDialog::getOpenFileName(this, "Choose CSV file", QString(), "CSV files (*.csv);;All files (*)");
    if (f.isEmpty()) return;
    fileEdit->setText(f);
    onReadColumns();
}

void MainWindow::onReadColumns() {
    std::vector<std::string> cols;
    if (!PeakAnalyzer::readHeader(fileEdit->text().toStdString(), cols)) {
        loadButton->setEnabled(false);
        return;
    }
    dateCombo->clear();
    valueCombo->clear();
    int guess = cols.size() > 1 ? 1 : 0;
    bool found = false;                          // first column that looks like temperature/rainfall wins
    for (size_t i = 0; i < cols.size(); i++) {
        QString name = QString::fromStdString(cols[i]);
        dateCombo->addItem(QString("[%1] %2").arg(i).arg(name));
        valueCombo->addItem(QString("[%1] %2").arg(i).arg(name));
        QString low = name.toLower();            // guess the value column from its name
        if (!found && (low.contains("temp") || low.contains("rain") || low.contains("hujan") || low == "rr")) {
            guess = (int)i;
            found = true;
        }
    }
    dateCombo->setCurrentIndex(0);
    valueCombo->setCurrentIndex(guess);
    loadButton->setEnabled(true);
    statusBar()->showMessage("Check the columns, then click 'Load data'.");
}

void MainWindow::onLoad() {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    statusBar()->showMessage("Reading file...");
    QApplication::processEvents();

    std::string message;
    bool ok = analyzer.load(fileEdit->text().toStdString(), dateCombo->currentIndex(),
                            valueCombo->currentIndex(), aggCombo->currentIndex() + 1, message);
    QApplication::restoreOverrideCursor();

    dataStatus->setText(QString::fromStdString(message));
    peakButton->setEnabled(ok);
    gcdButton->setEnabled(false);
    peakTable->setRowCount(0);
    peakStatus->setText("");
    if (ok) {
        showDailyChart();
        statusBar()->showMessage("Data loaded. Step 2: click 'Find peaks'.");
    }
}

void MainWindow::onFindPeaks() {
    if (!analyzer.isLoaded()) return;
    double threshold = 0;
    int count = analyzer.findPeaks(windowSpin->value(), percentSpin->value(), threshold);
    peakStatus->setText(QString("%1 peaks found (threshold %2)").arg(count).arg(threshold, 0, 'f', 2));

    peakTable->setRowCount(count);
    int row = 0;
    for (const PeakNode* p = analyzer.firstPeak(); p != nullptr; p = p->next, row++) {   // walk the linked list
        peakTable->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        peakTable->setItem(row, 1, new QTableWidgetItem(QString::asprintf("%04d-%02d-%02d", p->year, p->month, p->day)));
        peakTable->setItem(row, 2, new QTableWidgetItem(QString::number(p->value, 'f', 2)));
        peakTable->setItem(row, 3, new QTableWidgetItem(QString::number(p->interval)));
    }
    showDailyChart();
    gcdButton->setEnabled(count >= 2);
    statusBar()->showMessage(count >= 2 ? "Step 3: open the GCD tab." : "Need at least 2 peaks - lower the percentile or the window.");
}

void MainWindow::showDailyChart() {
    QLineSeries* line = new QLineSeries;
    line->setName("Daily value");
    double minX = 1e9, maxX = -1e9, minY = 1e300, maxY = -1e300;
    int i = 0;
    for (const DayNode* d = analyzer.firstDay(); d != nullptr; d = d->next, i++) {
        double x = yearFraction(d->year, d->month, d->day);
        double y = analyzer.valueAt(i);
        line->append(x, y);
        minX = std::min(minX, x); maxX = std::max(maxX, x);
        minY = std::min(minY, y); maxY = std::max(maxY, y);
    }
    QScatterSeries* dots = new QScatterSeries;
    dots->setName("Peaks");
    dots->setMarkerSize(9);
    dots->setColor(Qt::red);
    for (const PeakNode* p = analyzer.firstPeak(); p != nullptr; p = p->next)
        dots->append(yearFraction(p->year, p->month, p->day), p->value);

    QChart* chart = new QChart;
    chart->setTitle("Daily values and detected peaks");
    chart->addSeries(line);
    chart->addSeries(dots);
    QValueAxis* ax = new QValueAxis;
    int firstYear = (int)minX, lastYear = (int)maxX + 1;
    ax->setRange(firstYear, lastYear); ax->setLabelFormat("%.0f"); ax->setTitleText("Year");
    ax->setTickType(QValueAxis::TicksDynamic);
    ax->setTickAnchor(firstYear);
    ax->setTickInterval(lastYear - firstYear <= 15 ? 1 : 5);
    QValueAxis* ay = new QValueAxis;
    ay->setRange(minY - 1, maxY + 1); ay->setTitleText("Value");
    ay->applyNiceNumbers();
    chart->addAxis(ax, Qt::AlignBottom);
    chart->addAxis(ay, Qt::AlignLeft);
    line->attachAxis(ax); line->attachAxis(ay);
    dots->attachAxis(ax); dots->attachAxis(ay);

    QChart* old = dailyView->chart();
    dailyView->setChart(chart);
    delete old;
}

// =====================================================================
//  Tab 2: GCD
// =====================================================================
void MainWindow::onCalculateGcd() {
    GcdResult r;
    if (!analyzer.computeGCD(r)) { gcdOutput->setPlainText("Need at least 2 peaks."); return; }

    QString text;
    text += QString("Intervals between consecutive peaks (%1 values, days):\n").arg(r.intervals.size());
    for (size_t i = 0; i < r.intervals.size(); i++) text += QString::number(r.intervals[i]) + (i + 1 < r.intervals.size() ? ", " : "\n");
    text += "\n";
    text += QString("Iterative (loop)    GCD = %1     average time = %2 microseconds\n").arg(r.gcdIter).arg(r.iterMicroseconds, 0, 'f', 3);
    text += QString("Recursive           GCD = %1     average time = %2 microseconds\n").arg(r.gcdRec).arg(r.recMicroseconds, 0, 'f', 3);
    text += r.match ? "\nBoth implementations give the same result.\n" : "\nERROR: the results are different!\n";
    text += "\n";
    if (r.gcdIter == 1)
        text += "The GCD is 1: real weather peaks are irregular, so the intervals share no common divisor.\n";
    if (r.dominantPeriod > 0)
        text += QString("Dominant period: %1 days (divides %2 of %3 intervals).\n").arg(r.dominantPeriod).arg(r.dominantCount).arg(r.intervals.size());
    else
        text += "No dominant period of 2 days or more (a number dividing at least half of the intervals).\n";
    gcdOutput->setPlainText(text);
}

void MainWindow::onTryNumbers() {
    bool okA = false, okB = false;
    long long a = numAEdit->text().toLongLong(&okA);
    long long b = numBEdit->text().toLongLong(&okB);
    if (!okA || !okB || a < 0 || b < 0 || (a == 0 && b == 0)) {
        numResult->setText("Enter two non-negative whole numbers.");
        return;
    }
    numResult->setText(QString("Iterative = %1, Recursive = %2, steps = %3")
                       .arg(gcdIterative(a, b)).arg(gcdRecursive(a, b)).arg(countSteps(a, b)));
}

// =====================================================================
//  Tab 3: benchmark
// =====================================================================
QChart* MainWindow::makeBenchChart(const QString& title, const QString& xTitle,
                                   const std::vector<BenchRow>& rows, bool logX) {
    QLineSeries* it = new QLineSeries; it->setName("Iterative");
    QLineSeries* re = new QLineSeries; re->setName("Recursive");
    double maxY = 0;
    for (size_t i = 0; i < rows.size(); i++) {
        it->append(rows[i].param, rows[i].iterNs);
        re->append(rows[i].param, rows[i].recNs);
        maxY = std::max(maxY, std::max(rows[i].iterNs, rows[i].recNs));
    }
    QChart* chart = new QChart;
    chart->setTitle(title);
    chart->addSeries(it);
    chart->addSeries(re);

    QAbstractAxis* ax;
    double lo = rows.front().param, hi = rows.back().param;
    if (logX) {
        QLogValueAxis* l = new QLogValueAxis;
        l->setBase(10); l->setRange(lo, hi); l->setLabelFormat("%g");
        ax = l;
    } else {
        QValueAxis* v = new QValueAxis;
        v->setRange(lo, hi); v->setLabelFormat("%.0f");
        v->setTickType(QValueAxis::TicksDynamic);
        v->setTickAnchor(lo);
        v->setTickInterval(hi - lo <= 20 ? 1 : 5);
        ax = v;
    }
    ax->setTitleText(xTitle);
    QValueAxis* ay = new QValueAxis;
    ay->setRange(0, maxY * 1.15);
    ay->setTitleText("time per GCD call (ns)");
    ay->applyNiceNumbers();
    chart->addAxis(ax, Qt::AlignBottom);
    chart->addAxis(ay, Qt::AlignLeft);
    it->attachAxis(ax); it->attachAxis(ay);
    re->attachAxis(ax); re->attachAxis(ay);
    return chart;
}

void MainWindow::onRunBenchmark() {
    benchButton->setEnabled(false);
    QApplication::setOverrideCursor(Qt::WaitCursor);

    benchStatus->setText("Running experiment A (number of intervals)...");
    QApplication::processEvents();
    benchA = benchIntervals();
    benchStatus->setText("Running experiment B (size of a and b)...");
    QApplication::processEvents();
    benchB = benchMagnitude();
    benchStatus->setText("Running experiment C (Fibonacci worst case)...");
    QApplication::processEvents();
    benchC = benchFibonacci();

    QChart* oldA = viewA->chart(); viewA->setChart(makeBenchChart("A. Number of intervals", "number of intervals (log scale)", benchA, true)); delete oldA;
    QChart* oldB = viewB->chart(); viewB->setChart(makeBenchChart("B. Size of a and b", "number of digits", benchB, false)); delete oldB;
    QChart* oldC = viewC->chart(); viewC->setChart(makeBenchChart("C. Worst case: a = F(k+1), b = F(k)", "k", benchC, false)); delete oldC;

    bool allMatch = true;
    for (const BenchRow& r : benchA) allMatch = allMatch && r.match;
    for (const BenchRow& r : benchB) allMatch = allMatch && r.match;
    for (const BenchRow& r : benchC) allMatch = allMatch && r.match;
    benchStatus->setText(allMatch ? "Done. Both algorithms returned identical results in every test."
                                  : "Done, but some results DIFFER - check the code.");
    QApplication::restoreOverrideCursor();
    benchButton->setEnabled(true);
    saveButton->setEnabled(true);
}

void MainWindow::onSaveBenchmark() {
    QString f = QFileDialog::getSaveFileName(this, "Save benchmark", "bench_results.csv", "CSV files (*.csv)");
    if (f.isEmpty()) return;
    QFile file(f);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);
    out << "experiment,param,iter_ns,rec_ns,avg_steps,results_match\n";
    const std::vector<BenchRow>* sets[3] = {&benchA, &benchB, &benchC};
    const char* names[3] = {"A_intervals", "B_magnitude", "C_fibonacci"};
    for (int s = 0; s < 3; s++)
        for (const BenchRow& r : *sets[s])
            out << names[s] << "," << r.param << "," << r.iterNs << "," << r.recNs << "," << r.avgSteps << "," << (r.match ? 1 : 0) << "\n";
    statusBar()->showMessage("Saved " + f);
}
