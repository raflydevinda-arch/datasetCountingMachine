// core.cpp - implementation. Compiled WITHOUT optimization (-O0 / /Od, see CMakeLists.txt)
// so the recursive GCD really stays recursive and the comparison is fair.
#include "core.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>

using namespace std;

// =====================================================================
//  PART 1: THE TWO EUCLIDEAN ALGORITHMS
// =====================================================================
long long gcdIterative(long long a, long long b) {
    while (b != 0) {
        long long r = a % b;
        a = b;
        b = r;
    }
    return a;
}

long long gcdRecursive(long long a, long long b) {
    if (b == 0) return a;               // base case
    return gcdRecursive(b, a % b);      // recursive case
}

long long countSteps(long long a, long long b) {
    long long steps = 0;
    while (b != 0) {
        long long r = a % b;
        a = b;
        b = r;
        steps++;
    }
    return steps;
}

// =====================================================================
//  PART 2: DATE + CSV HELPERS
// =====================================================================
static bool isLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int dayNumber(int y, int m, int d) {         // days since 1900-01-01
    int daysInMonth[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int total = 0;
    for (int yr = 1900; yr < y; yr++) total += isLeap(yr) ? 366 : 365;
    for (int mo = 1; mo < m; mo++) {
        total += daysInMonth[mo - 1];
        if (mo == 2 && isLeap(y)) total++;
    }
    return total + d;
}

// accepts "YYYY-MM-DD ..." / "YYYY/MM/DD ..." / "DD-MM-YYYY ..." / "DD/MM/YYYY ..."
static bool parseDate(const string& s, int& y, int& m, int& d) {
    if (s.length() < 10) return false;
    if (s[4] == '-' || s[4] == '/') {
        y = atoi(s.substr(0, 4).c_str());
        m = atoi(s.substr(5, 2).c_str());
        d = atoi(s.substr(8, 2).c_str());
    } else {
        d = atoi(s.substr(0, 2).c_str());
        m = atoi(s.substr(3, 2).c_str());
        y = atoi(s.substr(6, 4).c_str());
    }
    return (y >= 1900 && m >= 1 && m <= 12 && d >= 1 && d <= 31);
}

static string getField(const string& line, int index) {     // field number `index` of a CSV line
    string field = "";
    int current = 0;
    bool inQuotes = false;
    for (size_t i = 0; i < line.length(); i++) {
        char c = line[i];
        if (c == '"') inQuotes = !inQuotes;
        else if (c == ',' && !inQuotes) {
            if (current == index) return field;
            current++;
            field = "";
        } else if (c != '\r' && c != '\n') field += c;
    }
    if (current == index) return field;
    return "";
}

static int countFields(const string& line) {
    int count = 1;
    bool inQuotes = false;
    for (size_t i = 0; i < line.length(); i++) {
        if (line[i] == '"') inQuotes = !inQuotes;
        else if (line[i] == ',' && !inQuotes) count++;
    }
    return count;
}

// =====================================================================
//  PART 3: PeakAnalyzer  (linked list of days -> arrays -> linked list of peaks)
// =====================================================================
PeakAnalyzer::PeakAnalyzer() {}
PeakAnalyzer::~PeakAnalyzer() { clearAll(); }

void PeakAnalyzer::clearPeaks() {
    while (peakHead != nullptr) { PeakNode* t = peakHead; peakHead = peakHead->next; delete t; }
    peaks = 0;
}

void PeakAnalyzer::clearAll() {
    clearPeaks();
    while (dayHead != nullptr) { DayNode* t = dayHead; dayHead = dayHead->next; delete t; }
    delete[] values;  values = nullptr;
    delete[] dayNums; dayNums = nullptr;
    days = 0; lastTouched = nullptr; loaded = false;
}

bool PeakAnalyzer::readHeader(const string& file, vector<string>& columns) {
    ifstream in(file.c_str());
    if (!in) return false;
    string line;
    getline(in, line);
    columns.clear();
    int n = countFields(line);
    for (int i = 0; i < n; i++) columns.push_back(getField(line, i));
    return true;
}

// Insert a reading into the linked list of days (list stays sorted by date)
void PeakAnalyzer::addReading(int y, int m, int d, double value) {
    int num = dayNumber(y, m, d);

    if (lastTouched != nullptr && lastTouched->dayNum == num) {   // same day as previous row
        lastTouched->sum += value;
        if (value > lastTouched->maxValue) lastTouched->maxValue = value;
        lastTouched->count++;
        return;
    }

    DayNode* prev = nullptr;
    DayNode* cur = dayHead;
    while (cur != nullptr && cur->dayNum < num) {     // walk to the right place
        prev = cur;
        cur = cur->next;
    }
    if (cur != nullptr && cur->dayNum == num) {       // day already in the list
        cur->sum += value;
        if (value > cur->maxValue) cur->maxValue = value;
        cur->count++;
        lastTouched = cur;
        return;
    }

    DayNode* n = new DayNode;                         // new node, insert between prev and cur
    n->year = y; n->month = m; n->day = d; n->dayNum = num;
    n->sum = value; n->maxValue = value; n->count = 1;
    n->next = cur;
    if (prev == nullptr) dayHead = n;
    else prev->next = n;
    lastTouched = n;
    days++;
}

bool PeakAnalyzer::load(const string& file, int dateCol, int valueCol, int aggType, string& message) {
    ifstream in(file.c_str());
    if (!in) { message = "Cannot open file."; return false; }
    clearAll();

    string line;
    getline(in, line);                                // skip header
    long rows = 0, skipped = 0;
    while (getline(in, line)) {
        int y, m, d;
        string dateText = getField(line, dateCol);
        string valueText = getField(line, valueCol);
        if (!parseDate(dateText, y, m, d) || valueText == "") { skipped++; continue; }
        addReading(y, m, d, atof(valueText.c_str()));
        rows++;
    }
    if (days == 0) { message = "No valid rows found. Check the date/value column selection."; return false; }

    // copy list -> arrays (direct access values[i] is needed for peak detection)
    values = new double[days];
    dayNums = new int[days];
    DayNode* p = dayHead;
    int i = 0;
    DayNode* last = dayHead;
    while (p != nullptr) {
        if (aggType == 1) values[i] = p->sum / p->count;
        else if (aggType == 3) values[i] = p->sum;
        else values[i] = p->maxValue;
        dayNums[i] = p->dayNum;
        i++;
        last = p;
        p = p->next;
    }
    loaded = true;

    char buf[256];
    snprintf(buf, sizeof buf, "Read %ld rows (%ld skipped) -> %d days, %04d-%02d-%02d to %04d-%02d-%02d",
             rows, skipped, days, dayHead->year, dayHead->month, dayHead->day,
             last->year, last->month, last->day);
    message = buf;
    return true;
}

// A day is a peak if it is the biggest within +-window days AND >= the chosen percentile.
int PeakAnalyzer::findPeaks(int window, double percent, double& threshold) {
    if (!loaded) return 0;

    // threshold: sort a COPY with insertion sort, take the value at the percentile
    double* sorted = new double[days];
    for (int i = 0; i < days; i++) sorted[i] = values[i];
    for (int i = 1; i < days; i++) {
        double key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j] > key) { sorted[j + 1] = sorted[j]; j--; }
        sorted[j + 1] = key;
    }
    int pos = (int)(percent / 100.0 * days);
    if (pos >= days) pos = days - 1;
    threshold = sorted[pos];
    delete[] sorted;

    clearPeaks();
    PeakNode* tail = nullptr;
    DayNode* dayPtr = dayHead;                        // walks together with i
    for (int i = 0; i < days; i++) {
        bool isPeak = (values[i] >= threshold);
        for (int k = i - window; k <= i + window && isPeak; k++) {
            if (k < 0 || k >= days || k == i) continue;
            int gap = dayNums[k] - dayNums[i];
            if (gap < 0) gap = -gap;
            if (gap > window) continue;               // only matters if the data has gaps
            if (values[k] > values[i]) isPeak = false;
            if (values[k] == values[i] && k < i) isPeak = false;     // tie: keep the first
        }
        if (isPeak) {
            PeakNode* n = new PeakNode;
            n->year = dayPtr->year; n->month = dayPtr->month; n->day = dayPtr->day;
            n->dayNum = dayPtr->dayNum;
            n->value = values[i];
            n->interval = (tail == nullptr) ? 0 : n->dayNum - tail->dayNum;
            n->next = nullptr;
            if (tail == nullptr) peakHead = n; else tail->next = n;  // append at the end
            tail = n;
            peaks++;
        }
        dayPtr = dayPtr->next;
    }
    return peaks;
}

bool PeakAnalyzer::computeGCD(GcdResult& r) const {
    if (peaks < 2) return false;
    r.intervals.clear();
    for (const PeakNode* p = peakHead->next; p != nullptr; p = p->next) r.intervals.push_back(p->interval);
    int n = (int)r.intervals.size();

    r.gcdIter = r.intervals[0];
    r.gcdRec = r.intervals[0];
    for (int i = 1; i < n; i++) r.gcdIter = gcdIterative(r.gcdIter, r.intervals[i]);
    for (int i = 1; i < n; i++) r.gcdRec = gcdRecursive(r.gcdRec, r.intervals[i]);
    r.match = (r.gcdIter == r.gcdRec);

    // timing: repeat many times because one run is too short to measure
    int repeat = 20000;
    long long sink = 0;
    clock_t t0 = clock();
    for (int k = 0; k < repeat; k++) {
        long long g = r.intervals[0];
        for (int i = 1; i < n; i++) g = gcdIterative(g, r.intervals[i]);
        sink += g;
    }
    clock_t t1 = clock();
    for (int k = 0; k < repeat; k++) {
        long long g = r.intervals[0];
        for (int i = 1; i < n; i++) g = gcdRecursive(g, r.intervals[i]);
        sink += g;
    }
    clock_t t2 = clock();
    r.iterMicroseconds = (double)(t1 - t0) / CLOCKS_PER_SEC / repeat * 1e6;
    r.recMicroseconds  = (double)(t2 - t1) / CLOCKS_PER_SEC / repeat * 1e6;
    if (sink == -1) r.match = false;                  // never true; keeps 'sink' used

    // dominant period: real data is noisy so the GCD is usually 1.
    long long biggest = 0;
    for (int i = 0; i < n; i++) if (r.intervals[i] > biggest) biggest = r.intervals[i];
    r.dominantPeriod = 0; r.dominantCount = 0;
    for (long long g = biggest; g >= 2 && r.dominantPeriod == 0; g--) {
        int c = 0;
        for (int i = 0; i < n; i++) if (r.intervals[i] % g == 0) c++;
        if (c * 2 >= n) { r.dominantPeriod = g; r.dominantCount = c; }
    }
    return true;
}

// =====================================================================
//  PART 4: BENCHMARK
// =====================================================================
static long long randomWithDigits(int digits) {       // random number with exactly `digits` digits
    long long r = 1 + rand() % 9;
    for (int i = 1; i < digits; i++) r = r * 10 + rand() % 10;
    return r;
}

vector<BenchRow> benchIntervals() {
    srand(42);
    vector<BenchRow> rows;
    int sizes[4] = {1000, 10000, 100000, 1000000};
    long long sink = 0;
    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        long long* arr = new long long[n];
        for (int i = 0; i < n; i++) arr[i] = 12 * randomWithDigits(5);
        int repeat = 10000000 / n; if (repeat < 1) repeat = 1;
        long long gi = 0, gr = 0;

        clock_t t0 = clock();
        for (int r = 0; r < repeat; r++) {
            long long g = arr[0];
            for (int i = 1; i < n; i++) g = gcdIterative(g, arr[i]);
            gi = g; sink += g;
        }
        clock_t t1 = clock();
        for (int r = 0; r < repeat; r++) {
            long long g = arr[0];
            for (int i = 1; i < n; i++) g = gcdRecursive(g, arr[i]);
            gr = g; sink += g;
        }
        clock_t t2 = clock();

        double calls = (double)repeat * (n - 1);
        BenchRow row;
        row.param = n;
        row.iterNs = (double)(t1 - t0) / CLOCKS_PER_SEC * 1e9 / calls;
        row.recNs  = (double)(t2 - t1) / CLOCKS_PER_SEC * 1e9 / calls;
        row.avgSteps = 0;
        row.match = (gi == gr);
        rows.push_back(row);
        delete[] arr;
    }
    if (sink == -1) rows.clear();
    return rows;
}

vector<BenchRow> benchMagnitude() {
    srand(42);
    vector<BenchRow> rows;
    int N = 100000;
    long long* A = new long long[N];
    long long* B = new long long[N];
    long long sink = 0;
    for (int digits = 1; digits <= 18; digits++) {
        for (int i = 0; i < N; i++) { A[i] = randomWithDigits(digits); B[i] = randomWithDigits(digits); }
        int repeat = 10;
        long long sumI = 0, sumR = 0, steps = 0;

        clock_t t0 = clock();
        for (int r = 0; r < repeat; r++) for (int i = 0; i < N; i++) sumI += gcdIterative(A[i], B[i]);
        clock_t t1 = clock();
        for (int r = 0; r < repeat; r++) for (int i = 0; i < N; i++) sumR += gcdRecursive(A[i], B[i]);
        clock_t t2 = clock();
        for (int i = 0; i < N; i++) steps += countSteps(A[i], B[i]);
        sink += sumI + sumR;

        double calls = (double)repeat * N;
        BenchRow row;
        row.param = digits;
        row.iterNs = (double)(t1 - t0) / CLOCKS_PER_SEC * 1e9 / calls;
        row.recNs  = (double)(t2 - t1) / CLOCKS_PER_SEC * 1e9 / calls;
        row.avgSteps = (double)steps / N;
        row.match = (sumI == sumR);
        rows.push_back(row);
    }
    delete[] A; delete[] B;
    if (sink == -1) rows.clear();
    return rows;
}

vector<BenchRow> benchFibonacci() {
    vector<BenchRow> rows;
    long long fib[92];
    fib[0] = 0; fib[1] = 1;
    for (int i = 2; i < 92; i++) fib[i] = fib[i - 1] + fib[i - 2];
    long long sink = 0;
    for (int k = 5; k <= 90; k += 5) {
        long long a = fib[k + 1], b = fib[k];
        int repeat = 200000;
        long long gi = 0, gr = 0;
        clock_t t0 = clock();
        for (int r = 0; r < repeat; r++) gi = gcdIterative(a, b);
        clock_t t1 = clock();
        for (int r = 0; r < repeat; r++) gr = gcdRecursive(a, b);
        clock_t t2 = clock();
        sink += gi + gr;
        BenchRow row;
        row.param = k;
        row.iterNs = (double)(t1 - t0) / CLOCKS_PER_SEC * 1e9 / repeat;
        row.recNs  = (double)(t2 - t1) / CLOCKS_PER_SEC * 1e9 / repeat;
        row.avgSteps = (double)countSteps(a, b);
        row.match = (gi == gr);
        rows.push_back(row);
    }
    if (sink == -1) rows.clear();
    return rows;
}
