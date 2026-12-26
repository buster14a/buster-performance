# Medians over the rounds, then the median over the link orders, in M user cycles and M instructions; ratios to clang-O2.
import sys, statistics as st, math
from collections import defaultdict
d = defaultdict(lambda: defaultdict(list)); bad = 0
for path in sys.argv[1:]:
    for line in open(path):
        f = line.rstrip('\n').split('\t')
        if f[0] == 'round' or len(f) < 11: continue
        prog, arm = f[1].split('/') if '/' in f[1] else ('speedtest1', f[1])
        a, v = arm.split('@'); d[(prog, a)][v].append((float(f[5]), float(f[7]), float(f[2]))); bad += f[10] != '0'
progs = []; arms = []
for p, a in d: 
    if p not in progs: progs.append(p)
    if a not in arms: arms.append(a)
def med(p, a, i): return st.median(st.median(x[i] for x in v) for v in d[(p, a)].values())
print("failed runs", bad)
for i, name in ((0, "M user cycles (over clang-O2)"), (1, "M instructions (over clang-O2)")):
    print(f"\n{name}"); print(f"{'':12}" + "".join(f"{p:>20}" for p in progs) + f"{'geomean':>10}")
    for a in arms:
        rs = [med(p, a, i) / med(p, 'clang-O2', i) for p in progs]
        print(f"{a:12}" + "".join(f"{med(p, a, i)/1e6:12.1f} ({r:.2f})" for p, r in zip(progs, rs)) + f"{math.exp(sum(map(math.log, rs))/len(rs)):10.3f}")
spread = {(p, a): max(st.median(x[0] for x in v) for v in vs.values()) / min(st.median(x[0] for x in v) for v in vs.values()) for (p, a), vs in d.items()}
print("\nlargest spread between link orders:", ", ".join(f"{p}/{a} {s:.3f}" for (p, a), s in sorted(spread.items(), key=lambda t: -t[1])[:4]))
