#!/usr/bin/env python3
# This software was partially written using Suggestions from GitHub Copilot.
import os
import sys
import unittest
from collections import Counter
from math import prod

DIR = os.path.dirname(os.path.abspath(__file__))
EXAMPLE = os.path.join(DIR, "example_input.txt")
INPUT = os.path.join(DIR, "input.txt")


def read_counts(filepath: str):
    with open(filepath) as fin:
        counts = Counter(int(x) for x in fin.read().split())
    # sorted by (count, number)
    return sorted((cnt, num) for num, cnt in counts.items())


def star1(filepath: str):
    return prod(num for _, num in read_counts(filepath)[-3:])


def star2(filepath: str):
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
