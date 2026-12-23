#!/usr/bin/env python3
"""buster#6135, X0.5: what a pause costs. usage: pauses.py budget-pause-PAD.txt...

A run's bodies and instances cost the same work apart and nested; the difference over the pauses is a pause. Each round pairs
the two orders, a placement's value is the median of its rounds, and a unit's is the median of the placements."""
import collections
import re
import statistics
import sys

EVENTS = ("cycles", "instructions", "mispredicts", "op-cache misses", "L1I misses")
UNITS = ("containers", "regex", "ranges", "llvm", "json")


def read(paths):
    runs = collections.defaultdict(dict)
    share = 100.0
    key = None
    for path in paths:
        for line in open(path):
            if line.startswith("= "):
                f = line.split()
                key = tuple(f[1:7])
            elif line.startswith("#") or key is None:
                continue
            else:
                f = line.rstrip("\n").split("\t")
                if f[0] == "all":
                    runs[key]["all"] = [int(x) for x in f[2:]]
                    runs[key]["tokens"] = int(f[1])
                elif f[0] == "counts":
                    d = dict(x.split("=") for x in f[1:])
                    runs[key]["pauses"] = int(d["pauses"])
                    share = min(share, float(d["running"]))
    return runs, share


def main():
    runs, share = read(sys.argv[1:])
    pads = sorted({k[4] for k in runs}, key=int)
    rounds = sorted({k[5] for k in runs}, key=int)
    print(f"{len(rounds)} rounds at each of {len(pads)} placements. The counters ran {share:.2f}% of the time.\n")
    print("## What a pause costs\n")
    print("| Interrupted, and by what | Unit | Pauses | Cycles a pause | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | Of the work |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    cases = (
        ("Reading a body, by reading a class", "classes", "read"), ("Reading a body, by reading another body", "functions", "read"),
        ("Reading a body, by copying a class", "classes", "tape"), ("Reading a body, by copying a body", "functions", "tape"), ("Copying a class, by copying another", "copies", "tape"),
    )
    summary = {}
    for title, what, method in cases:
        for unit in UNITS:
            per_pad = []
            shares = []
            for pad in pads:
                rows = []
                for r in rounds:
                    a = runs.get((unit, what, method, "apart", pad, r))
                    n = runs.get((unit, what, method, "nested", pad, r))
                    if a and n and n["pauses"]:
                        rows.append([(y - x) / n["pauses"] for x, y in zip(a["all"], n["all"])])
                        shares.append((n["all"][0] - a["all"][0]) / a["all"][0])
                        pauses = n["pauses"]
                per_pad.append([statistics.median(c) for c in zip(*rows)])
            value = [statistics.median(c) for c in zip(*per_pad)]
            cycles = [p[0] for p in per_pad]
            summary[title, unit] = value[0]
            print(f"| {title} | `{unit}` | {pauses:,} | **{value[0]:.0f}** | {min(cycles):.0f} to {max(cycles):.0f} | {value[1]:.0f} | {value[2]:.1f} | {value[3]:.0f} | {value[4]:.0f} | {100 * statistics.median(shares):+.1f}% |")
    print("\n## Four instances a pause\n")
    print("| Unit | One a pause: added, K cycles | Four a pause: added | Of one a pause |")
    print("| --- | ---: | ---: | ---: |")
    for unit in UNITS:
        one, four = [], []
        for pad in pads:
            for r in rounds:
                a = runs.get((unit, "classes", "tape", "apart", pad, r))
                n = runs.get((unit, "classes", "tape", "nested", pad, r))
                b = runs.get((unit, "classes", "tape", "batch4", pad, r))
                if a and n and b:
                    one.append(n["all"][0] - a["all"][0])
                    four.append(b["all"][0] - a["all"][0])
        x, y = statistics.median(one), statistics.median(four)
        print(f"| `{unit}` | {x / 1e3:.0f} | {y / 1e3:.0f} | {y / x:.2f} |")
    print("\n## The reader compiled for less code\n")
    print("| Unit | Nested in bodies | `-O3`, M cycles nested | `-O2` against it | `-Os` against it | Added by nesting: `-O3` | `-O2` | `-Os` |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for unit in UNITS:
        for what in ("classes", "functions"):
            nested, added = {}, {}
            for level in ("read", "read-O2", "read-Os"):
                xs, ys = [], []
                for pad in pads:
                    for r in rounds:
                        a = runs.get((unit, what, level, "apart", pad, r))
                        n = runs.get((unit, what, level, "nested", pad, r))
                        if a and n:
                            xs.append(n["all"][0])
                            ys.append((n["all"][0] - a["all"][0]) / a["all"][0])
                nested[level], added[level] = statistics.median(xs), statistics.median(ys)
            base = nested["read"]
            print(f"| `{unit}` | {what} | {base / 1e6:.2f} | {nested['read-O2'] / base:.3f} | {nested['read-Os'] / base:.3f} | {100 * added['read']:.1f}% | {100 * added['read-O2']:.1f}% | {100 * added['read-Os']:.1f}% |")


main()
