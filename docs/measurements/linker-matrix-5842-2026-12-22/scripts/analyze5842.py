#!/usr/bin/env python3
# analyze5842.py RESULTS_DIR > tables.md: medians and paired 95% intervals from results/time/INPUT.STATE.hN.tsv.
# A paired ratio divides two configurations' times of the same round of the same hold; main and p4871 are first
# averaged (geometric mean) over their two copies. The interval is the 2.5th to 97.5th percentile of the median of
# 10,000 bootstrap resamples of the rounds, drawn within each hold.
import glob, math, os, random, statistics, sys
R = sys.argv[1]
INPUTS = [("hello_pie", "hello, PIE"), ("hello_static", "hello, static"), ("sqlite_o", "SQLite `-O2`"),
          ("sqlite_g", "SQLite `-O2 -g`"), ("raddbg", "RAD Debugger `-O0 -g`"), ("synth_o", "512 C objects `-O2`"),
          ("synth_g", "512 C objects `-O2 -g`"), ("buster_self", "buster's 45 objects, static `-g`"),
          ("synthcpp_o", "128 C++ objects `-O2`"), ("synthcpp_g", "128 C++ objects `-O2 -g`")]
PEERS = ["bald", "wild", "mold", "lld"]
MODES = [("1t", "one lane, CPU 2"), ("1u", "one lane, unpinned"), ("mt", "default lanes")]
data, failures, stalls = {}, 0, {}
for path in sorted(glob.glob(R + "/time/*.tsv")):
    name, state, hold = os.path.basename(path)[:-4].split(".")
    rounds = {}
    for line in list(open(path))[1:]:
        f = line.rstrip("\n").split("\t")
        failures += f[8] != "0"
        rounds.setdefault(int(f[1]), {})[f[0]] = float(f[2])
        s = stalls.setdefault((name, state, hold), [0, 0, 0, 0, 0])
        s[0] += 1
        for i in range(4):
            s[i + 1] += int(f[9 + i])
    full = max(len(r) for r in rounds.values())
    data.setdefault((name, state), []).append([r for _, r in sorted(rounds.items()) if len(r) == full])
def value(r, name, mode):
    v = r[name + "_" + mode]
    if name in ("main", "p4871"):
        v = math.sqrt(v * r[name + "_b_" + mode])
    return v
def median_ms(key, name, mode):
    return statistics.median(value(r, name, mode) for h in data[key] for r in h) / 1000
def paired(key, a, amode, b, bmode, get=value):
    rng = random.Random(5842)
    holds = [[get(r, a, amode) / get(r, b, bmode) for r in h] for h in data[key]]
    mid = statistics.median(x for h in holds for x in h)
    draws = sorted(statistics.median(x for h in holds for x in rng.choices(h, k=len(h))) for _ in range(DRAWS))
    return mid, draws[int(DRAWS * .025)], draws[int(DRAWS * .975)]
DRAWS = int(os.environ.get("DRAWS", "10000"))
raw = lambda r, name, mode: r[name + "_" + mode]
ci = lambda t: "%.3f [%.3f, %.3f]" % t
lead = lambda t: "%.2fx [%.2f, %.2f]" % t
geo = lambda v: math.exp(sum(map(math.log, v)) / len(v))
print("Runs that exited other than 0: %d of %d.\n" % (failures, sum(s[0] for s in stalls.values())))
for state, title in (("warm", "Over its own last output"), ("fresh", "No output there")):
    have = [(k, t) for k, t in INPUTS if (k, state) in data]
    for mode, label in MODES:
        print("### %s, %s (median ms)\n" % (title, label))
        print("| Input | bald | wild | mold | LLD | main | main, equal work | Fastest other | Lead, default options | Lead, equal work |")
        print("| --- |" + " ---: |" * 6 + " --- | ---: | ---: |")
        leads = ([], [])
        for k, t in have:
            key = (k, state)
            m = {p: median_ms(key, p, mode) for p in PEERS}
            best = min(m, key=m.get)
            d, e = paired(key, best, mode, "main", mode), paired(key, best, mode, "main_eq", mode)
            leads[0].append(d[0]); leads[1].append(e[0])
            print("| %s | %s | %.3f | %.3f | %s | %s | %s |" % (t, " | ".join("%.3f" % m[p] for p in PEERS), median_ms(key, "main", mode),
                  median_ms(key, "main_eq", mode), best, lead(d), lead(e)))
        if have:
            print("| Geometric mean | | | | | | | | %.2fx | %.2fx |\n" % (geo(leads[0]), geo(leads[1])))
print("### main / #4871's build, paired (below 1: main is faster)\n")
print("| Input | Output | " + " | ".join(l for _, l in MODES) + " | Equal work: " + " | Equal work: ".join(l for _, l in MODES) + " |")
print("| --- | --- |" + " ---: |" * 6)
sums = {}
for k, t in INPUTS:
    for state in ("warm", "fresh"):
        if (k, state) in data:
            row = [paired((k, state), "main" + e, m, "p4871" + e, m) for e in ("", "_eq") for m, _ in MODES]
            sums.setdefault(state, []).append([x[0] for x in row])
            print("| %s | %s | %s |" % (t, state, " | ".join(map(ci, row))))
for state, rows in sums.items():
    print("| Geometric mean | %s | %s |" % (state, " | ".join("%.3f" % geo(c) for c in zip(*rows))))
print("\n### Second copy / first copy of the same executable, paired (the A/A control)\n")
print("| Input | Output | " + " | ".join("%s, %s" % (b, l) for b in ("main", "#4871") for _, l in MODES) + " |")
print("| --- | --- |" + " ---: |" * 6)
for k, t in INPUTS:
    for state in ("warm", "fresh"):
        if (k, state) in data:
            print("| %s | %s | %s |" % (t, state, " | ".join(ci(paired((k, state), b + "_b", m, b, m, raw)) for b in ("main", "p4871") for m, _ in MODES)))
print("\n### Placement and lanes on main, paired\n")
print("| Input | Output | Unpinned / pinned, one lane | Default lanes / one lane unpinned | Default lanes / one lane pinned | Equal work / default options, one lane pinned | Equal work / default options, default lanes |")
print("| --- | --- |" + " ---: |" * 5)
for k, t in INPUTS:
    for state in ("warm", "fresh"):
        if (k, state) in data:
            key = (k, state)
            print("| %s | %s | %s |" % (t, state, " | ".join(ci(x) for x in (paired(key, "main", "1u", "main", "1t"), paired(key, "main", "mt", "main", "1u"),
                  paired(key, "main", "mt", "main", "1t"), paired(key, "main_eq", "1t", "main", "1t"), paired(key, "main_eq", "mt", "main", "mt")))))
print("\n### Rounds, and the machine's counters summed over each hold's timed runs\n")
print("| Hold | Rounds | Runs | compact_stall | compact_fail | thp_fault_alloc | thp_fault_fallback |\n| --- |" + " ---: |" * 6)
for (k, state, hold), s in sorted(stalls.items()):
    print("| %s %s %s | %d | %s |" % (k, state, hold, len(data[(k, state)][int(hold[1:]) - 1]), " | ".join(map(str, s))))
