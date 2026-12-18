# AdventOfCode
Advent of Code adventures in C++ adventofcode.com/

# 2024 Languages by folder

- 2024/solution1 - Python3: run with `python3 main.py`
- 2024/solution2 - Java-11: compile with `javac -source 8 -target 8 src/Main.java` and run with `java -cp src Main`
- 2024/solution3 - C++-17
- 2024/solution4 - C++-17
- 2024/solution5 - C++-20
- 2024/solution6 - C++-17
- 2024/solution7 - Haskell: compile with `ghc ./main.hs` and run with `./main`
- 2024/solution8 - Kotlin: just open Kotlin project in IDEA Community and run it, or: compile with `kotlinc src/Main.kt -include-runtime -d solution8.jar` and run with `java -jar solution8.jar`
- 2025/solution9 - C++-17
- 2024/solution10 - C++-17
- 2024/solution11 - C++-17
- 2024/solution12 - C++-20
- 2024/solution13 - Python3: run with `python3 main.py`
- 2024/solution14 - C++-17
- 2024/solution15 - C++-20
- 2024/solution16 - C++-17
- 2024/solution17 - C++-17
- 2024/solution18 - C++-17
- 2024/solution19 - C++-17
- 2024/solution19 - C++-17
- 2024/solution20 - C++-17
- 2024/solution21 - C++-17
- 2024/solution22 - C++-20
- 2024/solution23 - C++-17
- 2024/solution24 - C++-20
- 2024/solution25 - C++-17

# 2025 Languages by folder

Solutions can be built into the folder `build` by command `cmake -B build -S . -DAOC_YEAR=2025` (the root `CMakeLists.txt` builds one year at a time and defaults to 2026)

- 2025/solution01 - Python3: run with `python3 main.py`
- 2025/solution02 - Haskell: compile with `ghc ./main.hs` and run with `./main`
- 2025/solution03 - C++-20
- 2025/solution04 - C++-20
- 2025/solution05 - C++-20
- 2025/solution06 - C++-20
- 2025/solution07 - C++-20
- 2025/solution08 - C++-20
- 2025/solution09 - C++-20
- 2025/solution10 - C++-20
- 2025/solution11 - C++-20
- 2025/solution12 - C++-20

# 2026 Languages by folder

Requirements: GCC 14 or newer (day 07 uses C++23 deducing this, `this auto& self`, and days 04 and 09 use `std::ranges::to`; on Ubuntu `sudo apt install g++-14`) and CMake 3.20+ (needed for C++23 mode). GoogleTest is used from the system if installed, otherwise fetched with FetchContent (network needed on the first configure).

Build all C++ days and run their tests:

    cmake -B build -S . -DCMAKE_CXX_COMPILER=g++-14   # omit the compiler flag if g++ is already 14+
    cmake --build build -j
    ctest --test-dir build

Each C++ day is a GoogleTest target `y2026_solutionNN_test`. `Sample.*` tests check the puzzle examples; `Real.*` tests run the star on the day's `input.txt` and print the answer. The answers are hidden for passing tests unless you add `-V`, for example `ctest --test-dir build -R 'y2026_solution07.Real' -V`. Not every day has a test for every star (day 07 has no `Sample.Part2`, only `Real.Part2`; day 12 has Part1 only), and a day is only as complete as its tests, so check the day's `solution.h`.

Python days: `cd 2026/solution01 && python3 main.py` (Python 3, standard library only). The script runs its example tests first, then prints both answers for the `input.txt` next to it.

- 2026/solution01 - Python3
- 2026/solution02 - Python3
- 2026/solution03 - Python3
- 2026/solution04 - C++-23
- 2026/solution05 - C++-23
- 2026/solution06 - C++-23
- 2026/solution07 - C++-23 (deducing this)
- 2026/solution08 - C++-23
- 2026/solution09 - C++-23
- 2026/solution10 - C++-23
- 2026/solution11 - C++-23 (`star2.py` is an extra Python version of star 2: `cd 2026/solution11 && python3 star2.py`)
- 2026/solution12 - C++-23
