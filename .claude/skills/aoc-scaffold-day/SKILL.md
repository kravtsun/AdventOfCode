---
name: aoc-scaffold-day
description: Scaffold a new Advent of Code C++ solution from a pasted puzzle statement. Use when the user pastes an AoC task description (or says "new day/task/solution", "prepare solution NN", "add part 2") in a repo with `<year>/solutionNN/` folders. Creates the solution folder, CMake wiring, split solution.h/test.cpp (test target only, no separate executable), extracts examples and expected answers per star into files and registers GoogleTest/CTest tests that are red until star1/star2 are implemented.
---

# AoC day scaffolding (C++)

Applies to repos laid out like `kravtsun/AdventOfCode`: root `CMakeLists.txt` that adds `aoc_utils` and `<year>/`; `<year>/CMakeLists.txt` that `add_subdirectory(solutionNN)`; the only target per solution is `y<year>_solutionNN_test`. If the repo does not look like that, stop and ask the user instead of improvising.

This skill **creates files on request**. It does not solve the puzzle. Leave `star1`/`star2` as stubs (the user implements them) unless the user explicitly asks for a solution.

## Workflow

1. **Scaffold** (deterministic part), from the repo root:
   ```bash
   python3 .claude/skills/aoc-scaffold-day/scaffold_day.py new [--year YYYY] [--day N]
   ```
   Year defaults to the highest `<year>/` folder with a `CMakeLists.txt`; day defaults to the next free `solutionNN`. The script is idempotent about repo-level setup (GoogleTest block in the root `CMakeLists.txt`, `add_subdirectory` line in the year `CMakeLists.txt`) and refuses to overwrite an existing solution folder. It prints the created paths.
   After scaffolding, create an empty `<year>/solutionNN/input.txt` for the user's puzzle input. Never overwrite an existing `input.txt`.

2. **Extract samples from the pasted statement** (your job; use the `create` tool, never shell redirection). Include every distinct example with an expected answer for the part being tested.
   - **Star 1**: use `example_input.txt` and `example_answer.txt` for the first example, then `example_input_2.txt` and `example_answer_2.txt`, `example_input_3.txt` and `example_answer_3.txt`, and so on.
   - **Star 2**: use `example_input2.txt` and `example_answer2.txt` for the first example, then `example_input2_2.txt` and `example_answer2_2.txt`, `example_input2_3.txt` and `example_answer2_3.txt`, and so on. Only create these when the user pastes part 2. If part 2 reuses a part 1 sample, still write its own copy.
   - Input goes in **verbatim**: keep leading/trailing spaces, blank lines, `.`/`#` grids and end with a single trailing newline. Rendered markdown may have collapsed whitespace or code fences; strip fences only.
   - Answer file contains only the answer and a newline. Take the value the statement says the sample produces for *that part* (e.g. "...so the answer is **42**"). The test compares text, so strings and big numbers work.
   - Do not guess an ambiguous or unstated expected value. Ask the user when clarification is needed; keep the corresponding answer file absent so the test stays red with a "missing answer" message.
   - If the statement contains no expected answer for a part, do not write its first answer file: the test must stay red with a "missing answer" message.

3. **Adapt the stub signatures only if the puzzle needs it** (`solution.h`): the `Input` type (default `std::vector<std::string>`) and `Answer` type (default `std::int64_t`; use `std::string` for text answers). Optionally fill `parse` for a trivial format. Do not implement `star1`/`star2`.

4. **Verify red**: build and run the tests; they must fail with "not implemented" (or "missing answer"), proving the harness works.
   ```bash
   cmake -B build -S . -DAOC_YEAR=<year> -DCMAKE_CXX_COMPILER=g++-14
   cmake --build build --target y<year>_solutionNN_test
   ctest --test-dir build -R '^y<year>_solutionNN\.' --verbose
   ```
   Test names are `y<year>_solutionNN.Sample.Part1` and `...Part2`; each logs every example filename, including passing examples. Use a fresh build directory if the existing build was configured with another compiler. The generated test target uses C++23. The first configure downloads GoogleTest unless a system GTest is found; `-DAOC_BUILD_TESTS=OFF` skips tests entirely. CTest does not rebuild: rebuild the `_test` target before `ctest`.

5. Tell the user: files created, which parts have samples, test status (red as expected), and that the answers for the real puzzle input come from the `Real.Part1`/`Real.Part2` tests of the same test target (printed as `[ answer   ] PartN: ...`; skipped while `input.txt` is empty; the user supplies its contents). There is no separate executable.

## Generated layout

```
<year>/solutionNN/
  CMakeLists.txt        # <target>_test only (GoogleTest, gtest_discover_tests)
  solution.h            # parse / star1 / star2 (header-only, namespace solution)
  test.cpp              # Sample.Part1/Part2 (data-driven from example_* files) + Real.Part1/Part2 (input.txt)
   input.txt             # empty placeholder for the user's puzzle input
  example_input.txt     # star 1 sample (step 2)
  example_answer.txt
   example_input_2.txt   # additional star 1 sample, when present
   example_answer_2.txt
  example_input2.txt    # star 2 sample, added when part 2 is pasted
  example_answer2.txt
   example_input2_2.txt  # additional star 2 sample, when present
   example_answer2_2.txt
```

`test.cpp` is generic and needs no edits when examples or part 2 arrive. Each part's test discovers its numbered pairs at runtime, logs every input filename, and runs all examples even if one fails or throws. A missing first sample, missing member of a numbered pair, empty answer file, or stub that throws fails the test (never skips). CTest shows logs from passing tests with `--verbose`.

## Adding part 2 later

When the user pastes part 2 for an existing solution: do **not** run `new`. Only do step 2 for star 2 (and step 3 if signatures must change), then step 4 for `Part2`.

## Notes

- Repo-level GoogleTest setup comes from `templates/root_gtest.cmake`; it prefers `find_package(GTest)` and falls back to a pinned FetchContent URL.
- Code style follows the repo's `CLAUDE.md` (2026: no `.clang-format`; 2025 style is 4-space indent, 80 columns).
