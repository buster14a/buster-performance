#!/usr/bin/env python3
# Paired ratios from probe.tsv: per script and link order, the median over rounds of split/base and base2/base
# (cycles:u and instructions:u), with a 95% bootstrap interval of the median (2,000 resamples, fixed seed).
import random
import statistics
import sys

rows = [l.rstrip("\n").split("\t") for l in open(sys.argv[1])][1:]
bad = [r for r in rows if r[6] != "0"]
d = {}
for r in rows:
    d[(r[1], r[2], r[3], r[0])] = (float(r[4]), float(r[5]))
scripts = []
for r in rows:
    if r[1] not in scripts:
        scripts.append(r[1])
rounds = sorted({r[0] for r in rows}, key=int)
rng = random.Random(5683)
print("failed runs: %d" % len(bad))
print("script\tord\tarm\tcycles ratio\t95%% CI\tinstructions ratio\tbase Mcycles")
for s in scripts:
    for o in ("0", "1", "2", "all"):
        for arm in ("split", "base2"):
            cr, ir, bc = [], [], []
            for ordv in (("0", "1", "2") if o == "all" else (o,)):
                for rd in rounds:
                    b = d.get((s, ordv, "base", rd))
                    x = d.get((s, ordv, arm, rd))
                    if b and x:
                        cr.append(x[0] / b[0])
                        ir.append(x[1] / b[1])
                        bc.append(b[0])
            med = statistics.median(cr)
            boots = sorted(statistics.median([rng.choice(cr) for _ in cr]) for _ in range(2000))
            print("%s\t%s\t%s\t%.4f\t[%.4f, %.4f]\t%.4f\t%.2f" % (s, o, arm, med, boots[50], boots[1949],
                                                                statistics.median(ir), statistics.median(bc) / 1e6))
