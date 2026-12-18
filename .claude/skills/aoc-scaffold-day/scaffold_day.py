#!/usr/bin/env python3
"""Scaffold a new Advent of Code C++ solution folder (see SKILL.md).

usage: scaffold_day.py new [--repo PATH] [--year YYYY] [--day N]
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

SKILL_DIR = Path(__file__).resolve().parent
TEMPLATES = SKILL_DIR / "templates"
GTEST_MARKER = "AOC_BUILD_TESTS"
FILES = ["solution.h", "test.cpp"]
LEGACY_FILES = ["CMakeLists.txt", *FILES]  # years without an aoc_add_day() helper


def fail(msg: str) -> None:
    sys.exit(f"error: {msg}")


def find_repo(arg: str | None) -> Path:
    if arg:
        return Path(arg).resolve()
    out = subprocess.run(["git", "rev-parse", "--show-toplevel"],
                         capture_output=True, text=True)
    if out.returncode != 0:
        fail("not inside a git repository; pass --repo")
    return Path(out.stdout.strip())


def detect_year(repo: Path) -> str:
    years = sorted(p.name for p in repo.iterdir()
                   if re.fullmatch(r"\d{4}", p.name) and (p / "CMakeLists.txt").is_file())
    if not years:
        fail("no <year>/CMakeLists.txt found; this repo layout is not supported")
    return years[-1]


def next_day(year_dir: Path) -> int:
    days = [int(m.group(1)) for p in year_dir.iterdir()
            if (m := re.fullmatch(r"solution(\d+)", p.name))]
    return max(days, default=0) + 1


def render(text: str, **values: str) -> str:
    for key, value in values.items():
        text = text.replace(f"@@{key}@@", value)
    return text


def ensure_root_gtest(repo: Path) -> bool:
    root = repo / "CMakeLists.txt"
    if not root.is_file():
        fail(f"{root} not found")
    text = root.read_text()
    if GTEST_MARKER in text:
        return False
    block = (TEMPLATES / "root_gtest.cmake").read_text()
    anchor = re.search(r"^set\(CMAKE_CXX_STANDARD[^\n]*\n", text, re.M)
    if not anchor:
        fail("cannot find `set(CMAKE_CXX_STANDARD ...)` in root CMakeLists.txt to anchor the GoogleTest block")
    root.write_text(text[:anchor.end()] + block + text[anchor.end():])
    return True


def uses_aoc_add_day(year_dir: Path) -> bool:
    return "aoc_add_day(" in (year_dir / "CMakeLists.txt").read_text()


def register_subdirectory(year_dir: Path, name: str, nn: str) -> bool:
    cmake = year_dir / "CMakeLists.txt"
    text = cmake.read_text()
    if uses_aoc_add_day(year_dir):
        # The year CMakeLists.txt loops `foreach(day 04 05 ...)` over aoc_add_day().
        m = re.search(r"^foreach\(day ([0-9 ]+)\)", text, re.M)
        if not m:
            fail(f"cannot find `foreach(day ...)` list in {cmake}")
        days = m.group(1).split()
        if nn in days:
            return False
        cmake.write_text(text[:m.start(1)] + " ".join(days + [nn]) + text[m.end(1):])
        return True
    line = f"add_subdirectory({name})"
    if line in text:
        return False
    if not text.endswith("\n"):
        text += "\n"
    cmake.write_text(text + line + "\n")
    return True


def cmd_new(args: argparse.Namespace) -> None:
    repo = find_repo(args.repo)
    year = args.year or detect_year(repo)
    year_dir = repo / year
    if not (year_dir / "CMakeLists.txt").is_file():
        fail(f"{year_dir}/CMakeLists.txt not found")
    day = args.day or next_day(year_dir)
    nn = f"{day:02d}"
    name = f"solution{nn}"
    dest = year_dir / name
    if dest.exists():
        fail(f"{dest} already exists; refusing to overwrite")

    dest.mkdir()
    files = FILES if uses_aoc_add_day(year_dir) else LEGACY_FILES
    for fname in files:
        text = render((TEMPLATES / fname).read_text(), YEAR=year, NN=nn, DAY=str(day))
        (dest / fname).write_text(text)

    gtest_added = ensure_root_gtest(repo)
    registered = register_subdirectory(year_dir, name, nn)

    print(f"created {dest}: {', '.join(files)}")
    print(f"{'added' if registered else 'already had'} {name} in {year_dir / 'CMakeLists.txt'}")
    if gtest_added:
        print(f"added GoogleTest setup (option {GTEST_MARKER}) to {repo / 'CMakeLists.txt'}")
    print(f"test target (the only target): y{year}_{name}_test")
    print("next: write example_input_1.txt and example_answer_star1_1.txt (star 1) from the statement")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="cmd", required=True)
    new = sub.add_parser("new", help="create a solution folder and register it")
    new.add_argument("--repo")
    new.add_argument("--year")
    new.add_argument("--day", type=int)
    new.set_defaults(func=cmd_new)
    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
