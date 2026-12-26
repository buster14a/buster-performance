# loops.py FILE...: ns per element of each kernel and arm (median over the files), over the first arm's, and geomeans by group.
import sys, math, statistics as st
from collections import defaultdict
d = defaultdict(lambda: defaultdict(list)); grp = {}; arms = []; dig = defaultdict(set)
for p in sys.argv[1:]:
    for line in open(p):
        f = line.split()
        if len(f) != 8: continue
        a, k, g, n, reps, sec, ns, h = f
        if a not in arms: arms.append(a)
        grp[k] = g; d[k][a].append(float(sec) / (float(reps) * float(n)) * 1e9); dig[k].add(h)
base = arms[0]
print(f"{'kernel':24}{'group':9}{base + ' ns/el':>16}" + "".join(f"{a:>12}" for a in arms[1:]))
gm = lambda v: math.exp(sum(map(math.log, v)) / len(v)); by = defaultdict(lambda: defaultdict(list))
for k in d:
    b = st.median(d[k][base]); r = {a: st.median(d[k][a]) / b for a in arms if d[k][a]}
    for a in r: by[grp[k]][a].append(r[a]); by['all'][a].append(r[a])
    print(f"{k:24}{grp[k]:9}{b:16.4f}" + "".join(f"{r.get(a, float('nan')):12.2f}" for a in arms[1:]) + ("" if len(dig[k]) == 1 else "  DIGESTS DIFFER"))
for g in by: print(f"{'geomean':24}{g:9}{len(by[g][base]):16d}" + "".join(f"{gm(by[g][a]):12.2f}" if by[g][a] else f"{'-':>12}" for a in arms[1:]))
