---
name: aoc-scaffold-day
description: Scaffold a new Advent of Code C++ solution from a pasted puzzle statement. Use when the user pastes an AoC task description (or says "new day/task/solution", "prepare solution NN", "add part 2") in a repo with `<year>/solutionNN/` folders. Creates the solution folder, CMake wiring, split solution.h/test.cpp (test target only, no separate executable), extracts examples and expected answers per star into files and registers GoogleTest/CTest tests that are red until star1/star2 are implemented.
---

# AoC day scaffolding (C++)

Applies to repos laid out like `kravtsun/AdventOfCode`: root `CMakeLists.txt` that adds `aoc_utils` and `<year>/`; `<year>/CMakeLists.txt` that calls `aoc_add_day(NN)` for each day in its `foreach(day ...)` list (older years: `add_subdirectory(solutionNN)` with a per-day CMakeLists.txt); the only target per solution is `y<year>_solutionNN_test`. If the repo does not look like that, stop and ask the user instead of improvising.

This skill **creates files on request**. It does not solve the puzzle. Leave `star1`/`star2` as stubs (the user implements them) unless the user explicitly asks for a solution.

## Workflow

1. **Scaffold** (deterministic part), from the repo root:
   ```bash
   python3 .claude/skills/aoc-scaffold-day/scaffold_day.py new [--year YYYY] [--day N]
   ```
   Year defaults to the highest `<year>/` folder with a `CMakeLists.txt`; day defaults to the next free `solutionNN`. The script is idempotent about repo-level setup (GoogleTest block in the root `CMakeLists.txt`, day number in the year `CMakeLists.txt`) and refuses to overwrite an existing solution folder. It prints the created paths.
   After scaffolding, create an empty `<year>/solutionNN/input.txt` for the user's puzzle input. Never overwrite an existing `input.txt`.

2. **Extract samples from the pasted statement** (your job; use the `create` tool, never shell redirection). Include every distinct example with an expected answer for the part being tested.
   - Number each example independently for each star, starting at 1. Expected answers are always per-star: `example_answer_star1_1.txt`, `example_answer_star2_1.txt`, and so on.
   - Reuse an input across stars with `example_input_N.txt` when the sample input is the same. If a star has a different input for that sample, use `example_input_starK_N.txt`; the test prefers this star-specific input and otherwise falls back to `example_input_N.txt`.
   - Only create star 2 files when the user pastes part 2. If part 2 reuses a part 1 sample, reuse its shared input file and write a separate star 2 answer file.
   - Task goes in **verbatim**: keep leading/trailing spaces, blank lines, `.`/`#` grids and end with a single trailing newline. Rendered markdown may have collapsed whitespace or code fences; strip fences only.
   - Answer file contains only the answer and a newline. Take the value the statement says the sample produces for *that part* (e.g. "...so the answer is **42**"). The test compares text, so strings and big numbers work.
   - Do not guess an ambiguous or unstated expected value. Ask the user when clarification is needed and leave the corresponding answer file absent. If the sample is registered for testing, the missing answer fails that sample; otherwise it is not discovered until a per-star input or answer file exists.
   - If the statement contains no expected answer for a part, do not register that example for that star. A numbered sample is checked when either its star-specific input or its per-star answer file exists; any registered sample missing its input or answer fails with a "missing" message.

3. **Adapt the stub signatures only if the puzzle needs it** (`solution.h`): the `Task` type (default `std::vector<std::string>`) and `Answer` type (default `std::int64_t`; use `std::string` for text answers). Optionally fill `parse` for a trivial format. Do not implement `star1`/`star2`.

4. **Verify red**: build and run the tests; when at least one sample is registered, they must fail with "not implemented" (or "missing answer"), proving the harness works. With no registered samples and an empty `input.txt`, the tests may pass because there is no puzzle execution to check.
   ```bash
   cmake -B build -S . -DAOC_YEAR=<year> -DCMAKE_CXX_COMPILER=g++-14
   cmake --build build --target y<year>_solutionNN_test
   ctest --test-dir build -R '^y<year>_solutionNN\.' --verbose
   ```
   Test names are `y<year>_solutionNN.Sample.Part1` and `...Part2`; each logs every discovered example input filename, including passing examples. The sample tests discover numbered per-star inputs/answers; if no sample files are registered for a star, that star's sample test has no examples to check. Use a fresh build directory if the existing build was configured with another compiler. The generated test target uses C++26 (`-std=c++2c` via `aoc_add_day`) in years that define `aoc_add_day`, and C++23 with the per-day `CMakeLists.txt` template otherwise. The first configure downloads GoogleTest unless a system GTest is found; `-DAOC_BUILD_TESTS=OFF` skips tests entirely. CTest does not rebuild: rebuild the `_test` target before `ctest`.

5. Tell the user: files created, which parts have samples, test status (red as expected), and that the answers for the real puzzle input come from the `Real.Part1`/`Real.Part2` tests of the same test target (printed as `[ answer   ] PartN: ...`; skipped while `input.txt` is empty; the user supplies its contents). There is no separate executable.

## Generated layout

```
<year>/solutionNN/
  CMakeLists.txt        # only for years without aoc_add_day(); <target>_test only
  solution.h            # parse / star1 / star2 (header-only, namespace solution)
  test.cpp              # Sample.Part1/Part2 (data-driven from example_* files) + Real.Part1/Part2 (input.txt)
  input.txt             # empty placeholder for the user's puzzle input
  example_input_1.txt   # shared sample input, reused by either star
  example_answer_star1_1.txt
  example_answer_star2_1.txt
  example_input_star2_2.txt   # optional star-specific input when it differs
  example_answer_star2_2.txt
```

`test.cpp` is a few lines on top of the shared `aoc_utils/aoc_test.h` harness (`AOC_TEST_DAY(solution)`) and needs no edits when examples or part 2 arrive. Each part discovers sample numbers from the matching `example_input_starK_N.txt` and `example_answer_starK_N.txt` files, prefers a star-specific input, and falls back to the shared `example_input_N.txt`. It logs each discovered input and checks all discovered samples even if one fails or throws. A registered sample with a missing input or answer, an empty answer file, or a stub that throws fails the test. CTest shows logs from passing tests with `--verbose`.

## Adding part 2 later

When the user pastes part 2 for an existing solution: do **not** run `new`. Add a per-star answer file for each part 2 example, reuse an existing shared input when the sample is unchanged, and add `example_input_star2_N.txt` only when its input differs. Then do step 3 if signatures must change and step 4 for `Part2`.

## Notes

- Repo-level GoogleTest setup comes from `templates/root_gtest.cmake`; it prefers `find_package(GTest)` and falls back to a pinned FetchContent URL.
- Code style follows the repo's `CLAUDE.md` (2026: no `.clang-format`; 2025 style is 4-space indent, 80 columns).
