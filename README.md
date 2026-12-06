# GCD of Peak Intervals (Qt desktop app, C++)

## Build (Qt 6 + CMake)
1. Install Qt 6 with the **Qt Charts** module (Qt online installer -> tick "Qt Charts"), plus Qt Creator.
2. Qt Creator: File -> Open File or Project -> choose `CMakeLists.txt` -> Configure -> Run.
   (Command line: `cmake -S . -B build && cmake --build build`, then run `build/gcdapp`.)

## How to use
1. Tab 1: pick a CSV, check the date/value columns, choose average/max/sum per day, **Load data**, then **Find peaks**.
2. Tab 2: **Calculate GCD** - runs the iterative and the recursive Euclidean algorithm on the peak intervals.
3. Tab 3: **Run benchmark** - 3 experiments with graphs; **Save results as CSV** for your report.

## Files
- core.h / core.cpp : all logic in plain C++ (linked lists, arrays, loops, recursion, benchmark). No Qt.
- mainwindow.h / .cpp, main.cpp : the window (buttons, table, charts).
- CMakeLists.txt : core.cpp is compiled with optimization OFF so the recursion is not turned into a loop.
