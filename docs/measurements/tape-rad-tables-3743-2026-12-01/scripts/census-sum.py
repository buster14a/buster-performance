#!/usr/bin/env python3
# Summarize census files: census-sum.py FILE... (several runs of one unit: the per-cell minimum is taken)
import sys, collections
names = ["gen+other", "lex", "resolve", "engine", "define", "condition", "skip", "include", "directive", "refill"]
runs = []
for path in sys.argv[1:]:
    clock = {}; count = {}; files = {}
    for line in open(path):
        p = line.rstrip("\n").split("\t")
        if p[0] == "clock": clock[p[1]] = int(p[2])
        elif p[0] == "count": count[p[1]] = int(p[2])
        elif p[0] == "file": files[p[1]] = [int(x) for x in p[2:]]
    runs.append((clock, count, files))
clock = {k: min(r[0][k] for r in runs) for k in runs[0][0]}
count = runs[0][1]
files = {k: [min(r[2][k][i] for r in runs) for i in range(len(runs[0][2][k]))] for k in runs[0][2]}
total = sum(clock.values())
print("ticks total %.2f M;" % (total / 1e6), "  ".join("%s %.2f M (%.1f%%)" % (k, v / 1e6, 100.0 * v / total) for k, v in clock.items()))
print("counts:", "  ".join("%s %d" % kv for kv in count.items()))
def cat(path):
    if "headers/clang" in path: return "clang"
    if "headers/system" in path: return "system"
    if "headers/gui" in path: return "gui"
    if "third_party" in path: return "third_party"
    if "/generated/" in path: return "rad-generated"
    if "/src/" in path: return "rad"
    return "other"
agg = collections.defaultdict(lambda: [0] * (4 + len(names) + 1))
for path, v in files.items():
    a = agg[cat(path)]
    a[0] += 1
    for i, x in enumerate(v): a[1 + i] += x
print("%-14s %5s %10s %9s %9s %9s | %s" % ("category", "files", "bytes", "tokens", "front", "gen", " ".join("%8s" % n[:8] for n in names[1:])))
for k, a in sorted(agg.items(), key=lambda kv: -(kv[1][3] + kv[1][4])):
    print("%-14s %5d %10d %9d %9.2f %9.2f | %s" % (k, a[0], a[1], a[2], a[3] / 1e6, a[4] / 1e6, " ".join("%8.2f" % (x / 1e6) for x in a[6:5 + len(names)])))
top = sorted(files.items(), key=lambda kv: -(kv[1][2] + kv[1][3]))[:int(__import__("os").environ.get("TOP", "25"))]
print("top files by front+gen ticks (M): bytes tokens front gen | lex resolve engine define cond skip include directive refill")
for path, v in top:
    print("%-58s %8d %7d %6.2f %6.2f | %s" % (path[-58:], v[0], v[1], v[2] / 1e6, v[3] / 1e6, " ".join("%5.2f" % (x / 1e6) for x in v[5:4 + len(names)])))
