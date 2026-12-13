import re
import sys
from pathlib import Path

INF = float("inf")
TARGET = 2026
INSTRUCTION = re.compile(
    r"acc = (?:acc \+ (-?\d+)|(-?\d+) - acc)(?: if acc ([<>]) (-?\d+))?$")


def merge(intervals):
    merged = []
    for lo, hi in sorted(i for i in intervals if i[0] <= i[1]):
        if merged and merged[-1][1] + 1 >= lo:
            merged[-1][1] = max(merged[-1][1], hi)
        else:
            merged.append([lo, hi])
    return [tuple(i) for i in merged]


def intersect(intervals, lo, hi):
    return [(max(a, lo), min(b, hi)) for a, b in intervals]


def preimage(intervals, line):
    m = INSTRUCTION.match(line)
    assert m, line
    add, sub, cmp, threshold = m.groups()

    # Condition holds on [cond_lo, cond_hi]; the rest is left unchanged.
    cond_lo, cond_hi = -INF, INF
    skip_lo, skip_hi = -INF, INF
    if cmp == "<":
        cond_hi, skip_lo = int(threshold) - 1, int(threshold)
    elif cmp == ">":
        cond_lo, skip_hi = int(threshold) + 1, int(threshold)
    else:
        skip_lo, skip_hi = 1, 0  # empty

    if add is not None:
        shifted = [(a - int(add), b - int(add)) for a, b in intervals]
    else:
        shifted = [(int(sub) - b, int(sub) - a) for a, b in intervals]

    return merge(intersect(shifted, cond_lo, cond_hi) +
                 intersect(intervals, skip_lo, skip_hi))


def star2(lines):
    intervals = [(TARGET, TARGET)]
    for line in reversed(lines):
        intervals = preimage(intervals, line)
    return sum(b - a + 1 for a, b in intervals)


if __name__ == "__main__":
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("input.txt")
    print(star2([l for l in path.read_text().splitlines() if l.strip()]))
