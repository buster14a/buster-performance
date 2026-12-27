#!/usr/bin/env python3
"""Aggregate 9-round medians over placements and repeats."""
from collections import defaultdict
from statistics import median, geometric_mean
from math import isfinite
import sys
samples = defaultdict(dict)
targets = set()

for path in sys.argv[1:]:
    with open(path) as f:
        for line in f:
            tag, kernel, length, arm, rnd, cycles = line.split()
            arch, pad, repeat = tag.split(".")
            targets.add((arch, repeat))
            key = (arch, kernel, length, arm, pad, repeat)
            assert rnd not in samples[key], (key, rnd)
            assert isfinite(float(cycles)) and float(cycles) > 0
            samples[key][rnd] = float(cycles)
assert targets
expected = {
    (arch, kernel, length, arm, pad, repeat)
    for arch, repeat in targets
    for kernel in ("axpy", "clamp", "dot", "dot2", "sum")
    for length in ("short", "4096")
    for arm in (("cc_", "one_", "two_", "auto_") if kernel in ("axpy", "clamp") else ("cc_", "auto_"))
    for pad in ("0", "16", "32", "48")
}
assert set(samples) == expected, set(samples) ^ expected
arms = defaultdict(list)
for key, data in samples.items():
    assert set(data) == set(map(str, range(1, 10))), (key, data)
    arms[key[:4]].append(median(data.values()))
for arch in sorted({k[0] for k in arms}):
    print(arch)
    print("loop length clang one two auto one/cc two/cc auto/cc")
    for kernel in ("axpy", "clamp", "dot", "dot2", "sum"):
        for length in ("short", "4096"):
            values = [geometric_mean(arms[arch, kernel, length, a + "_"]) if (arch, kernel, length, a + "_") in arms else 0 for a in ("cc", "one", "two", "auto")]
            print(kernel, length, *(f"{v:.2f}" if v else "-" for v in values), *(f"{v/values[0]:.4f}" if v else "-" for v in values[1:]))
