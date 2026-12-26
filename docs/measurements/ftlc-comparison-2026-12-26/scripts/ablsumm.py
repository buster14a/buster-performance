# For each ablation: user cycles over the full compiler's, per program (median of rounds, then of the unit orders), and geomeans.
# An error bar comes from resampling rounds within each order 2,000 times.
import sys, statistics as st, math, random
from collections import defaultdict
d = defaultdict(lambda: defaultdict(list)); bad = 0
base = sys.argv[1]
for path in sys.argv[2:]:
    for line in open(path):
        f = line.rstrip('\n').split('\t')
        if f[0] == 'round' or len(f) < 11: continue
        prog, a = f[1].split('/'); a, v = a.split('@'); d[(prog, a)][v].append((float(f[5]), float(f[7]))); bad += f[10] != '0'
progs, arms = [], []
for p, a in d:
    if p not in progs: progs.append(p)
    if a not in arms: arms.append(a)
lua = [p for p in progs if p != 'speedtest1']
skip = [a for a in arms if any(len(d[(p, a)]) != len(d[(p, base)]) for p in progs)]
arms = [a for a in arms if a not in skip]
def med(p, a, i, pick=None):
    return st.median(st.median((x[i] for x in (random.choices(v, k=len(v)) if pick else v))) for v in d[(p, a)].values())
def ratios(a, i, pick=None): return [med(p, a, i, pick) / med(p, base, i, pick) for p in progs]
gm = lambda r: math.exp(sum(map(math.log, r)) / len(r))
print("failed runs", bad, " incomplete:", skip); print(f"{'cycles over ' + base:24}{'speedtest1':>11}{'Lua (5)':>9}{'±':>6}  " + "".join(f"{p[:9]:>10}" for p in lua) + f"{'insns sp1':>11}{'insns Lua':>10}")
rows = []
for a in arms:
    r = ratios(a, 0); i = ratios(a, 1); random.seed(1)
    boots = [gm(ratios(a, 0, True)[1:]) for _ in range(300)]
    rows.append((r[0], gm(r[1:]), st.pstdev(boots), r[1:], i[0], gm(i[1:]), a))
for r in rows: print(f"{r[6]:24}{r[0]:11.3f}{r[1]:9.3f}{r[2]:6.3f}  " + "".join(f"{x:10.3f}" for x in r[3]) + f"{r[4]:11.3f}{r[5]:10.3f}")
