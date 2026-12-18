# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

Personal Advent of Code (adventofcode.com) solutions, one folder per year (`2023/`, `2024/`, `2025/`, `2026/`), each containing `solutionNN/` subfolders. There is no single language or build system across the whole repo — conventions shifted year to year. `README.md` lists the language and run command for every `2024`, `2025` and `2026` solution folder; check it before assuming how a given solution is built.

## Per-year conventions

- **2023**: standalone `main.cpp` files, no build system. Compile directly, e.g. `g++ -std=c++17 -O2 main.cpp -o main && ./main`.
- **2024**: mixed languages (C++17/20, Python3, Haskell, Kotlin, Java). Some C++ solutions have their own standalone `CMakeLists.txt` (e.g. `2024/solution10`), others are compiled directly like 2023. See `README.md` for the exact command per solution.
- **2025**: almost all C++23, built via the root `CMakeLists.txt`, which adds `2025/` (whose `CMakeLists.txt` adds each `solutionNN` as a subdirectory/target). One Python and one Haskell solution remain (run directly per `README.md`).
- **2026**: days 01–03 are Python 3 (`main.py`, standard library only); days 04–12 are C++ compiled in C++26 mode (`-std=c++2c`, added per target because CMake < 3.30 cannot request C++26 for GCC 14). `2026/CMakeLists.txt` defines `aoc_add_day(NN)` and calls it for every C++ day in a `foreach`; there are no per-day `CMakeLists.txt` files.

The root `CMakeLists.txt` is a single project that adds `aoc_utils` and one year directory, chosen by the `AOC_YEAR` cache variable (default `2026`, also `2025`); it defaults `CMAKE_BUILD_TYPE` to Release. Each year's `CMakeLists.txt` defines `AOC_YEAR` (from its directory name) as a compile definition. 2025 targets are named `y2025_solutionNN` (binary `solutionNN`); 2026 days are only test targets `y2026_solutionNN_test`.

## Building and running

- 2026: `cmake -B build -S . -DCMAKE_CXX_COMPILER=g++-14 && cmake --build build -j && ctest --test-dir build` (add `-V` to see the `[ answer   ]` lines).
- 2025: `cmake -B build -S . -DAOC_YEAR=2025 && cmake --build build`, then run e.g. `./build/2025/solution03/solution03`.
- Each C++ solution target links against the shared `aoc_utils` static library and expects to be run with its working directory able to resolve `CMAKE_SOURCE_DIR` and `AOC_YEAR` (baked in at compile time: `CMAKE_SOURCE_DIR` by `aoc_utils`, `AOC_YEAR` by each year's `CMakeLists.txt`), **not** the input files relative to the binary.
- 2025 has no test suite; correctness is checked manually against `example_input.txt`, then `input.txt`.
- 2026 C++ days are GoogleTest targets `y2026_solutionNN_test`: `Sample.PartN` checks `example_input*` against `example_answer_starN_*.txt`, `Real.PartN` prints the answer for `input.txt`. Each day's `test.cpp` is a few lines using the macros in `aoc_utils/include/aoc_utils/aoc_test.h` (`AOC_TEST_DAY`, or `AOC_TEST_SAMPLE`/`AOC_TEST_REAL` when a day lacks some tests).

## `aoc_utils` shared library

`aoc_utils/` (C++23, used by 2025 and 2026 solutions) provides:

- `aoc_test.h`: the shared GoogleTest harness for 2026 days (sample discovery, answer printing).
- `io_helpers.h`: `read_lines(path)`, `split_blocks(lines)` (blank-line separated groups), `split_words(s, sep = ' ')` (non-empty `string_view` pieces), `char2digit(c)`, and `get_input_filepath(filename, itask)` / `get_example_input_filepath(itask)`.
- `grid.h`: helpers for `vector<string>` grids addressed `(row, col)`, namespace `aoc_utils::grid`: `Dir` (UP, DOWN, LEFT, RIGHT), `NDIR`, `DI`/`DJ` step tables in that order, `reverse_dir(k)` (`k ^ 1`), `in_bounds`, `is_free(g, i, j, wall = '#')`, and `cells(n, m)` (row-major `(i, j)` range).
- `point.h`: `PointTmpl<T, N>` — a 2D/3D point with `x()/y()/z()`, `+`/`-`/scalar `*`, `midpoint`, a `std::hash` specialisation, `dist`/`distSquared`, and `left()/right()/up()/down()` helpers for 2D grid movement (x = column, y = row).
- `field.h` / `field.cpp`: `Field` — a char-grid wrapper over `vector<string>` indexed by `Field::Point` (`PointTmpl<int, 2>`), with `is_good_point`, `height`/`width`, and `symbol_location`.

## Solution structure

Each `solutionNN/` directory typically contains `main.cpp` (or `main.py`/`main.hs`/etc.), `example_input.txt`, and `input.txt` (sometimes multiple numbered example inputs, e.g. `example_input1.txt`, `example_input2.txt`). C++ solutions commonly define `star1`/`star2` functions for the two parts of each day's puzzle, called from `main()` against first the example then the real input. 2026 C++ days instead have `solution.h` (`parse`/`star1`/`star2` in namespace `solution`), a short `test.cpp`, and per-star sample files `example_input_N.txt` / `example_input_starK_N.txt` with `example_answer_starK_N.txt`.

## Style

- `2025/.clang-format` (Google-based, 4-space indent, 80-column limit, attached braces) applies to 2025 C++ sources. No `.clang-format` exists for 2026 yet.
- `aoc_notes.md` is a personal scratchpad of reusable snippets (BFS template, Fenwick tree, Eratosthenes sieve, inversion counting, etc.) and a running TODO list of style cleanups the author intends to apply — it is reference material, not code that's part of any build.
