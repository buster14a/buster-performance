#!/usr/bin/env python3
# summarize.py RESULTS: the medians of g2.sh's rounds (rounds.txt), a build a column, and the head's difference.
import statistics
import sys

results = sys.argv[1]
rows = {}
bad = 0
for line in open(results + "/rounds.txt"):
    fields = line.split()
    if len(fields) < 5 or fields[2] != "status":
        continue
    side = fields[1]
    if fields[3] != "0":
        bad += 1
        continue
    for pair in fields[4:]:
        value, event = pair.split(",")
        rows.setdefault(event, {}).setdefault(side, []).append(float(value))
print("rounds a build: %d (a compile that failed: %d)" % (len(rows["instructions:u"]["base"]), bad))
print("%-16s %16s %16s %10s   %s" % ("event", "base median", "head median", "head-base", "ranges (base; head)"))
for event in ("instructions:u", "cycles:u", "cycles:k", "task-clock"):
    base = rows[event]["base"]
    head = rows[event]["head"]
    b = statistics.median(base)
    h = statistics.median(head)
    form = "%.3f" if event == "task-clock" else "%.0f"
    print("%-16s %16s %16s %+9.3f%%   %s to %s; %s to %s" % (event, form % b, form % h, 100.0 * (h - b) / b, form % min(base), form % max(base), form % min(head), form % max(head)))
pairs = [100.0 * (h - b) / b for b, h in zip(rows["cycles:u"]["base"], rows["cycles:u"]["head"])]
print("cycles:u, head over base by round: median %+.3f%%, %+.3f%% to %+.3f%%, above in %d of %d rounds" % (statistics.median(pairs), min(pairs), max(pairs), sum(1 for p in pairs if p > 0), len(pairs)))
counts = [h - b for b, h in zip(rows["instructions:u"]["base"], rows["instructions:u"]["head"])]
print("instructions:u, head less base by round: median %+.0f, %+.0f to %+.0f" % (statistics.median(counts), min(counts), max(counts)))
