# t2.py FILE...: microseconds a call of Track 2's kernels, each arm over clang -O3 -march=znver5 (medians over the files), geomeans by group.
import sys, math, statistics as st
from collections import defaultdict
d = defaultdict(lambda: defaultdict(list)); grp = {}; arms = []; dig = defaultdict(set)
for p in sys.argv[1:]:
    for line in open(p):
        f = line.split()
        if len(f) != 7: continue
        a, k, g, v, reps, sec, h = f
        if a == "hand" and v != "hand_avx512": continue
        if a not in arms: arms.append(a)
        grp[k] = g; d[k][a].append(float(sec) / float(reps) * 1e6); dig[k].add(h)
base = arms[0]; gm = lambda v: math.exp(sum(map(math.log, v)) / len(v)); by = defaultdict(lambda: defaultdict(list))
print(f"{'kernel':34}{'grp':5}{base + ' us':>14}" + "".join(f"{a:>12}" for a in arms[1:]))
for k in sorted(d, key=lambda k: grp[k]):
    if not d[k][base]: continue
    b = st.median(d[k][base]); r = {a: st.median(d[k][a]) / b for a in arms if d[k][a]}
    for a in r: by[grp[k]][a].append(r[a]); by["all"][a].append(r[a])
    print(f"{k:34}{grp[k]:5}{b:14.3f}" + "".join(f"{r[a]:12.3f}" if a in r else f"{'-':>12}" for a in arms[1:]) + ("" if len(dig[k]) == 1 else "  digests differ"))
for g in by: print(f"{'geomean':34}{g:5}{len(by[g][base]):14d}" + "".join(f"{gm(by[g][a]):12.3f}" if by[g][a] else f"{'-':>12}" for a in arms[1:]))
