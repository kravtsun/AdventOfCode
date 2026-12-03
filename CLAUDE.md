# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

Personal Advent of Code (adventofcode.com) solutions, one folder per year (`2023/`, `2024/`, `2025/`, `2026/`), each containing `solutionNN/` subfolders. There is no single language or build system across the whole repo — conventions shifted year to year. `README.md` lists the language and run command for every `2024` and `2025` solution folder; check it before assuming how a given solution is built.

## Per-year conventions

- **2023**: standalone `main.cpp` files, no build system. Compile directly, e.g. `g++ -std=c++17 -O2 main.cpp -o main && ./main`.
- **2024**: mixed languages (C++17/20, Python3, Haskell, Kotlin, Java). Some C++ solutions have their own standalone `CMakeLists.txt` (e.g. `2024/solution10`), others are compiled directly like 2023. See `README.md` for the exact command per solution.
- **2025**: almost all C++20, built via the `2025/CMakeLists.txt` project (`AOC_2025`), which pulls in `../aoc_utils` and adds each `solutionNN` as a subdirectory/target. One Python and one Haskell solution remain (run directly per `README.md`).
- **2026**: C++20 only, built via the root `CMakeLists.txt` (project `AdventOfCode`), which adds `aoc_utils` and each `2026/solutionNN` as a subdirectory/target.

Root `CMakeLists.txt` and `2025/CMakeLists.txt` are **independent CMake projects** (different project names, both separately depending on `aoc_utils`) — there is no single top-level build that covers both years at once.

## Building and running

- 2026 (and the shared root build): `cmake -B build -S . && cmake --build build`, then run e.g. `./build/2026/solution01/solution01`.
- 2025: `cmake -B build -S 2025 && cmake --build build`, then run the resulting `solutionNN` binary.
- Each C++ solution target links against the shared `aoc_utils` static library and expects to be run with its working directory able to resolve `CMAKE_SOURCE_DIR` (baked in at compile time via `target_compile_definitions`), **not** the input files relative to the binary.
- There is no test suite; correctness is checked manually by running against `example_input.txt` first, then `input.txt`, and comparing the printed result against the Advent of Code website's accepted answer.

## `aoc_utils` shared library

`aoc_utils/` (C++20, used by 2025 and 2026 solutions) provides:

- `io_helpers.h`: `read_lines(path)`, `char2digit(c)`, and `get_input_filepath(filename, itask)` / `get_example_input_filepath(itask)`.
- `point.h`: `PointTmpl<T, N>` — a 2D/3D point with `x()/y()/z()`, arithmetic operators, `dist`/`distSquared`, and `left()/right()/up()/down()` helpers for 2D grid movement.
- `field.h` / `field.cpp`: `Field` — a char-grid wrapper over `vector<string>` indexed by `Field::Point` (`PointTmpl<int, 2>`), with `is_good_point`, `height`/`width`, and `symbol_location`.

**Known quirk**: `get_input_filepath` in `io_helpers.h` currently hardcodes the path prefix `"2026/solution" + <two-digit itask>"`. It resolves correctly for 2026 solutions but will build the wrong path for 2025 (and any other year) solutions that call it — check this hardcoded prefix before trusting input-path resolution outside the current year.

## Solution structure

Each `solutionNN/` directory typically contains `main.cpp` (or `main.py`/`main.hs`/etc.), `example_input.txt`, and `input.txt` (sometimes multiple numbered example inputs, e.g. `example_input1.txt`, `example_input2.txt`). C++ solutions commonly define `star1`/`star2` functions for the two parts of each day's puzzle, called from `main()` against first the example then the real input.

## Style

- `2025/.clang-format` (Google-based, 4-space indent, 80-column limit, attached braces) applies to 2025 C++ sources. No `.clang-format` exists for 2026 yet.
- `aoc_notes.md` is a personal scratchpad of reusable snippets (BFS template, Fenwick tree, Eratosthenes sieve, inversion counting, etc.) and a running TODO list of style cleanups the author intends to apply — it is reference material, not code that's part of any build.
