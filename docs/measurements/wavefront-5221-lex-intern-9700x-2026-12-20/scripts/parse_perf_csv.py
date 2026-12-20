#!/usr/bin/env python3
import sys

path, corp, pad, var, evset, rep = sys.argv[1:7]
vals = {}
min_run = 100.0
for line in open(path):
    line = line.strip()
    if not line or line.startswith("#"):
        continue
    parts = line.split(",")
    val = int(parts[0])
    ev = parts[2]
    run_pct = float(parts[4]) if len(parts) > 4 and parts[4] else 100.0
    if run_pct < min_run:
        min_run = run_pct
    vals[ev] = val

if min_run < 99.5:
    sys.stderr.write("FAIL multiplexed: %s p%s %s ev%s min_run=%.2f\n" % (corp, pad, var, evset, min_run))
    sys.exit(1)

if evset == "1":
    print("%s\t%s\t%s\t1\t%s\t%d\t%d\t%d\t%d\t0\t0\t0\t%.2f" % (
        corp, pad, var, rep,
        vals["cycles:u"], vals["instructions:u"], vals["branches:u"], vals["branch-misses:u"], min_run))
else:
    print("%s\t%s\t%s\t2\t%s\t%d\t0\t0\t0\t%d\t%d\t%d\t%.2f" % (
        corp, pad, var, rep,
        vals["cycles:u"], vals["r04ae:u"], vals["r0229:u"], vals["r0224:u"], min_run))
