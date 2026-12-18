#!/usr/bin/env python3
# This software was partially written using Suggestions from GitHub Copilot.
import sys
import unittest
from collections import Counter
from math import prod
from pathlib import Path

DIR = Path(__file__).resolve().parent
EXAMPLE = DIR / "example_input.txt"
INPUT = DIR / "input.txt"


def read_counts(filepath: Path) -> list[tuple[int, int]]:
    with open(filepath) as fin:
        counts = Counter(int(x) for x in fin.read().split())
    # sorted by (count, number)
    return sorted((cnt, num) for num, cnt in counts.items())


def star1(filepath: Path) -> int:
    return prod(num for _, num in read_counts(filepath)[-3:])


def star2(filepath: Path) -> int:
    return prod(num for _, num in read_counts(filepath)[:3])


class ExampleTest(unittest.TestCase):
    def test_star1(self):
        self.assertEqual(star1(EXAMPLE), 186276)

    def test_star2(self):
        self.assertEqual(star2(EXAMPLE), 193050)


if __name__ == '__main__':
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ExampleTest)
    if not unittest.TextTestRunner(stream=sys.stderr).run(suite).wasSuccessful():
        sys.exit(1)
    print(star1(INPUT))
    print(star2(INPUT))
