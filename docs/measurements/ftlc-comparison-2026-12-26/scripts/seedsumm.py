# seedsumm.py BASE FILE...: user cycles (and instructions) of each arm over BASE's, paired by seed: mean of the seeds' ratios with
# the standard error of that mean, and the geomean of Lua's five scripts per seed.
import sys, math, statistics as st
from collections import defaultdict
d = defaultdict(lambda: defaultdict(list)); base = sys.argv[1]; arms = []; bad = 0
for p in sys.argv[2:]:
    for line in open(p):
        f = line.rstrip("\n").split("\t")
        if f[0] == "round" or len(f) < 11: continue
        prog, a = f[1].split("/"); a, s = a.split("@"); d[(prog, a)][s].append((float(f[5]), float(f[7]))); bad += f[10] != "0"
        if a not in arms: arms.append(a)
lua = ["arithmetic", "calls", "closures", "strings", "tables"]
def med(p, a, s, i): return st.median(x[i] for x in d[(p, a)][s])
def ratio(p, a, i): return {s: med(p, a, s, i) / med(p, base, s, i) for s in d[(p, a)] if s in d[(p, base)]}
def ms(v): v = list(v); return st.mean(v), (st.stdev(v) / math.sqrt(len(v)) if len(v) > 1 else 0)
def pc(t): return f"{(t[0] - 1) * 100:+6.1f} ±{t[1] * 100:3.1f}"
print(f"failed runs: {bad}; seeds: {len(d[('speedtest1', base)])}; rounds: {len(next(iter(d[('speedtest1', base)].values())))}; % of {base}'s user cycles")
print(f"{'arm':22}{'speedtest1':>13}{'Lua, all 5':>13}" + "".join(f"{p:>13}" for p in lua) + f"{'insns sp1':>11}{'insns Lua':>11}")
for a in arms:
    r = {p: ratio(p, a, 0) for p in ["speedtest1"] + lua}; i = {p: ratio(p, a, 1) for p in r}
    gm = lambda t: [math.exp(sum(math.log(t[p][s]) for p in lua) / 5) for s in t[lua[0]]]
    print(f"{a:22}{pc(ms(r['speedtest1'].values())):>13}{pc(ms(gm(r))):>13}" + "".join(f"{pc(ms(r[p].values())):>13}" for p in lua) + f"{(ms(i['speedtest1'].values())[0] - 1) * 100:+11.1f}{(ms(gm(i))[0] - 1) * 100:+11.1f}")
