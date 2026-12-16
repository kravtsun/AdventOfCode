#!/usr/bin/env python3
# This software was partially written using Suggestions from GitHub Copilot.
import os
import re
import sys
import unittest

DIR = os.path.dirname(os.path.abspath(__file__))
INPUT = os.path.join(DIR, "input.txt")


def read_lines(filepath: str):
    with open(filepath) as fin:
        return fin.read().splitlines()


def star1(filepath: str):
    lines = read_lines(filepath)
    h, w = len(lines), len(lines[0])
    res = 0
    for i in range(h):
        for j in range(w):
            if lines[i][j] == '.':
                continue
            for ii in range(i + 1, min(h, w - j + i)):
                jj = j + (ii - i)
                if lines[ii][jj] == '.':
                    continue
                if (lines[i][j] == lines[ii][jj]
                        and lines[i][jj] != '.' and lines[ii][j] != '.'):
                    res += 1
    return res


def star2(filepath: str):
    lines = read_lines(filepath)
    h, w = len(lines), len(lines[0])
    res = 0
    for i in range(h):
        for j in range(w):
            if lines[i][j] == '.':
                continue
            for ii in range(i, h):
                for jj in range(j + 1, w):
                    if lines[ii][jj] == '.':
                        continue
                    di, dj = ii - i, jj - j
                    i3, j3 = ii + dj, jj - di
                    i4, j4 = i3 - di, j3 - dj
                    if not (0 <= i3 < h and 0 <= j3 < w):
                        continue
                    if not (0 <= i4 < h and 0 <= j4 < w):
                        continue
                    if lines[i3][j3] != '.' and lines[i4][j4] != '.':
                        res += 1
    return res


class ExampleTest(unittest.TestCase):
    def check(self, star_no: int, star):
        pattern = re.compile(rf"example_answer_star{star_no}_(\d+)\.txt")
        indices = sorted(int(m.group(1)) for name in os.listdir(DIR)
                         if (m := pattern.fullmatch(name)))
        self.assertTrue(indices)
        for n in indices:
            input_path = os.path.join(DIR, f"example_input_star{star_no}_{n}.txt")
            if not os.path.exists(input_path):
                input_path = os.path.join(DIR, f"example_input_{n}.txt")
            with open(os.path.join(DIR, f"example_answer_star{star_no}_{n}.txt")) as fin:
                expected = fin.read().strip()
            with self.subTest(sample=os.path.basename(input_path)):
                self.assertEqual(str(star(input_path)), expected)

    def test_star1(self):
        self.check(1, star1)

    def test_star2(self):
        self.check(2, star2)


if __name__ == '__main__':
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ExampleTest)
    if not unittest.TextTestRunner(stream=sys.stderr).run(suite).wasSuccessful():
        sys.exit(1)
    print(star1(INPUT))
    print(star2(INPUT))
