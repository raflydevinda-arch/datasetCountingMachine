// core.h - the "brain" of the program. NO Qt code here: only plain C++
// (linked lists, arrays, loops, recursion). The window (mainwindow.cpp) just calls these.
#pragma once
#include <string>
#include <vector>

// ---------- the two Euclidean algorithms ----------
long long gcdIterative(long long a, long long b);   // uses a loop
long long gcdRecursive(long long a, long long b);   // calls itself
long long countSteps(long long a, long long b);     // number of modulo steps (for analysis)

// ---------- linked-list nodes ----------
struct DayNode {                 // one day (all hourly rows of that day are combined)
    int year, month, day;
    int dayNum;                  // days since 1900-01-01
    double sum, maxValue;
    int count;
    DayNode* next;
};

struct PeakNode {                // one peak
    int year, month, day;
    int dayNum;
    double value;
    int interval;                // days since previous peak (0 for the first)
    PeakNode* next;
};

struct GcdResult {
    std::vector<long long> intervals;
    long long gcdIter = 0, gcdRec = 0;
    double iterMicroseconds = 0, recMicroseconds = 0;
    bool match = false;
    long long dominantPeriod = 0;    // biggest g >= 2 dividing at least half of the intervals (0 = none)
    int dominantCount = 0;
};

struct BenchRow {
    int param;                   // n, number of digits, or k depending on the experiment
    double iterNs, recNs;        // average nanoseconds per GCD call
    double avgSteps;
    bool match;
};

// ---------- data handling ----------
class PeakAnalyzer {
public:
    PeakAnalyzer();
    ~PeakAnalyzer();
    PeakAnalyzer(const PeakAnalyzer&) = delete;
    PeakAnalyzer& operator=(const PeakAnalyzer&) = delete;

    static bool readHeader(const std::string& file, std::vector<std::string>& columns);
    // aggType: 1 = average, 2 = maximum, 3 = sum (per day)
    bool load(const std::string& file, int dateCol, int valueCol, int aggType, std::string& message);
    int findPeaks(int window, double percent, double& threshold);
    bool computeGCD(GcdResult& result) const;

    bool isLoaded() const { return loaded; }
    int dayCount() const { return days; }
    int peakCount() const { return peaks; }
    const DayNode* firstDay() const { return dayHead; }
    const PeakNode* firstPeak() const { return peakHead; }
    double valueAt(int i) const { return values[i]; }   // value of the i-th day

private:
    void addReading(int y, int m, int d, double value);
    void clearPeaks();
    void clearAll();

    DayNode* dayHead = nullptr;
    PeakNode* peakHead = nullptr;
    DayNode* lastTouched = nullptr;
    int days = 0, peaks = 0;
    double* values = nullptr;
    int* dayNums = nullptr;
    bool loaded = false;
};

// ---------- benchmark experiments ----------
std::vector<BenchRow> benchIntervals();   // A: different number of intervals
std::vector<BenchRow> benchMagnitude();   // B: different size of a and b (1..18 digits)
std::vector<BenchRow> benchFibonacci();   // C: worst case, consecutive Fibonacci numbers
