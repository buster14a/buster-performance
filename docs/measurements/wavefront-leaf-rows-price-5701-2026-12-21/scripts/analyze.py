#!/usr/bin/env python3
"""Gate 1 of buster#5701: medians, stage splits and leaf-row prices from the B1 and B2 run tables.

usage: analyze.py OPHIST b1 B1_RUNS [B1_RUNS...]
       analyze.py OPHIST b2 B2_RUNS
Every delta is paired by round (the arms of one round ran within a second of each other); the interval is a
percentile bootstrap of the median over rounds (10,000 resamples, fixed seed).
"""
import csv
import random
import statistics
import sys

COLS = ["cycles_u", "instructions_u", "branches_u", "branch_misses_u"]


def read(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def med(xs):
    return statistics.median(xs)


def ci(xs, rng):
    n = len(xs)
    meds = sorted(statistics.median([xs[rng.randrange(n)] for _ in range(n)]) for _ in range(10000))
    return meds[249], meds[9749]


def b1(paths, rows, rng):
    val = {}
    base = 0
    for p in paths:
        runs = read(p)
        for r in runs:
            val[(base + int(r["round"]), r["arm"], r["mode"])] = {c: float(r[c]) for c in COLS}
        base += 1 + max(int(r["round"]) for r in runs)
    rounds = list(range(base))
    arms = [a for a in ["stock", "m0", "m1", "m2", "m3"] if (0, a, "full") in val]
    modes = ["fe_only", "skip_fin", "full"]
    print("# B1 on sqlite3.c, whole process: median over %d rounds" % len(rounds))
    print("arm\tmode\trows\tcycles_u\tinstructions_u\tbranches_u\tbranch_misses_u")
    for a in arms:
        for m in modes:
            print("%s\t%s\t%d\t%s" % (a, m, rows[a], "\t".join("%.0f" % med([val[(r, a, m)][c] for r in rounds]) for c in COLS)))
    print()
    print("# B1 stages, paired by round: lower = skip_fin - fe_only, finalize = full - skip_fin, both = full - fe_only")
    print("arm\tstage\tcycles_u\tinstructions_u\tbranch_misses_u")
    stage = {}
    for a in arms:
        for name, hi, lo in [("lower", "skip_fin", "fe_only"), ("finalize", "full", "skip_fin"), ("both", "full", "fe_only")]:
            for c in COLS:
                stage[(a, name, c)] = [val[(r, a, hi)][c] - val[(r, a, lo)][c] for r in rounds]
            print("%s\t%s\t%.0f\t%.0f\t%.0f" % (a, name, med(stage[(a, name, "cycles_u")]), med(stage[(a, name, "instructions_u")]),
                                              med(stage[(a, name, "branch_misses_u")])))
    print()
    print("# B1 against leaf mode 0, same mode of the same round (the front end is the same code in every arm)")
    print("arm\tmode\tcol\tdelta_median\tci95_lo\tci95_hi\trows_changed\tper_row")
    for a in [x for x in arms if x != "m0"]:
        dr = rows[a] - rows["m0"]
        for m in modes:
            for c in ["cycles_u", "instructions_u", "branch_misses_u"]:
                xs = [val[(r, a, m)][c] - val[(r, "m0", m)][c] for r in rounds]
                lo, hi = ci(xs, rng)
                print("%s\t%s\t%s\t%.0f\t%.0f\t%.0f\t%d\t%s" % (a, m, c, med(xs), lo, hi, dr, ("%.2f" % (med(xs) / dr)) if dr != 0 else "-"))
    print()
    print("# B1 stage deltas against leaf mode 0, paired by round")
    print("arm\tstage\tcol\tdelta_median\tci95_lo\tci95_hi\trows_changed\tper_row")
    for a in [x for x in arms if x != "m0"]:
        dr = rows[a] - rows["m0"]
        for name in ["lower", "finalize", "both"]:
            for c in ["cycles_u", "instructions_u", "branch_misses_u"]:
                xs = [x - y for x, y in zip(stage[(a, name, c)], stage[("m0", name, c)])]
                lo, hi = ci(xs, rng)
                print("%s\t%s\t%s\t%.0f\t%.0f\t%.0f\t%d\t%s" % (a, name, c, med(xs), lo, hi, dr, ("%.2f" % (med(xs) / dr)) if dr != 0 else "-"))


def b2(path, rows, rng):
    runs = read(path)
    rounds = sorted({int(r["round"]) for r in runs})
    iters = float(runs[0]["iters"])
    val = {(int(r["round"]), r["dump"], r["mode"]): {c: float(r[c]) for c in COLS} for r in runs}
    dumps = ["m0", "m1", "m3"]
    stages = [("load", "load", None), ("k_livedce", "live", "load"), ("k_match", "match", "live"), ("k_ra", "all", "match")]
    print("# B2 kernels on the dumps, one iteration = (mode - mode before) / %d, paired by round, median over %d rounds" % (iters, len(rounds)))
    print("# (load is the whole --load-only process, not divided)")
    print("dump\tstage\trows\tcycles_u\tinstructions_u\tbranch_misses_u\tcycles_per_row")
    stage = {}
    for d in dumps:
        for name, hi, lo in stages:
            for c in COLS:
                if lo is None:
                    stage[(d, name, c)] = [val[(r, d, hi)][c] for r in rounds]
                else:
                    stage[(d, name, c)] = [(val[(r, d, hi)][c] - val[(r, d, lo)][c]) / iters for r in rounds]
            print("%s\t%s\t%d\t%.0f\t%.0f\t%.0f\t%.2f" % (d, name, rows[d], med(stage[(d, name, "cycles_u")]), med(stage[(d, name, "instructions_u")]),
                                                        med(stage[(d, name, "branch_misses_u")]), med(stage[(d, name, "cycles_u")]) / rows[d]))
    print()
    print("# B2 against the mode-0 dump, paired by round")
    print("dump\tstage\tcol\tdelta_median\tci95_lo\tci95_hi\trows_changed\tper_row")
    for d in ["m1", "m3"]:
        dr = rows[d] - rows["m0"]
        for name, _, _ in stages:
            for c in ["cycles_u", "instructions_u", "branch_misses_u"]:
                xs = [x - y for x, y in zip(stage[(d, name, c)], stage[("m0", name, c)])]
                lo, hi = ci(xs, rng)
                print("%s\t%s\t%s\t%.0f\t%.0f\t%.0f\t%d\t%.2f" % (d, name, c, med(xs), lo, hi, dr, med(xs) / dr))


def main():
    rows = {}
    with open(sys.argv[1]) as f:
        cur = None
        for line in f:
            line = line.strip()
            if line.startswith("== "):
                cur = line[3:]
            elif line.startswith("rows\t") and cur is not None:
                rows[cur] = int(line.split("\t")[1])
    rng = random.Random(5701)
    if sys.argv[2] == "b1":
        b1(sys.argv[3:], rows, rng)
    else:
        b2(sys.argv[3], rows, rng)


if __name__ == "__main__":
    main()
