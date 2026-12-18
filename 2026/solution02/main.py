#!/usr/bin/env python3
# This software was partially written using Suggestions from GitHub Copilot.
import sys
import unittest
from collections import Counter
from pathlib import Path

DIR = Path(__file__).resolve().parent
EXAMPLE1 = DIR / "example_input.txt"
EXAMPLE2 = DIR / "example_input2.txt"
INPUT = DIR / "input.txt"

CHARS = "roygbv"
STAR2_ORDER = "rvbgyo"


def read_lines(filepath: Path) -> list[str]:
    with open(filepath) as fin:
        return [line.strip() for line in fin if line.strip()]


def star1_line(line: str) -> int:
    res = 0
    pos = 0
    for c in line:
        char_pos = CHARS.index(c)
        if char_pos <= pos:
            res += char_pos + len(CHARS) - pos
        else:
            res += char_pos - pos
        pos = char_pos
    return res


def star2_line(line: str) -> int:
    cnt = Counter(line)
    res = 0
    prev_pos = 0
    for c in STAR2_ORDER:
        if cnt[c] == 0:
            continue
        next_pos = CHARS.index(c)
        if next_pos != prev_pos:
            res += (next_pos - prev_pos) % len(CHARS)
            cnt[c] -= 1
        prev_pos = next_pos
        res += len(CHARS) * cnt[c]
    return res


def star1(filepath: Path) -> list[int]:
    return [star1_line(line) for line in read_lines(filepath)]


def star2(filepath: Path) -> list[int]:
    return [star2_line(line) for line in read_lines(filepath)]


class ExampleTest(unittest.TestCase):
    def test_star1(self):
        self.assertEqual(star1(EXAMPLE1), [16, 11, 30, 35])

    def test_star2(self):
        self.assertEqual(star2(EXAMPLE2), [32, 33, 55, 103])


if __name__ == '__main__':
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ExampleTest)
    if not unittest.TextTestRunner(stream=sys.stderr).run(suite).wasSuccessful():
        sys.exit(1)
    print(*star1(INPUT))
    print(*star2(INPUT))
