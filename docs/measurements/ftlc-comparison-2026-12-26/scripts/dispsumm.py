# dispsumm.py FILE: Lua's scripts with one shared dispatch jump ("one") and with a jump of its own at each place ("each"): user cycles,
# paired by placement (12: 3 link orders x 4 paddings), mean of the ratios with its standard error, and the range.
import sys, math, statistics as st
from collections import defaultdict
d = defaultdict(list); bad = 0
for p in sys.argv[1:]:
    for l in open(p):
        f = l.rstrip("\n").split("\t")
        if f[0] == "round" or len(f) < 11: continue
        t, a = f[1].split("/"); a, s = a.split("@"); d[(t, a, int(s))].append((float(f[5]), float(f[7]))); bad += f[10] != "0"
ts = ["arithmetic", "calls", "closures", "strings", "tables"]; print(f"failed runs {bad}; rounds {len(d[(ts[0], 'one', 1)])}"); g = defaultdict(list)
for t in ts:
    r = [st.median(x[0] for x in d[(t, "each", s)]) / st.median(x[0] for x in d[(t, "one", s)]) for s in range(1, 13)]
    i = [st.median(x[1] for x in d[(t, "each", s)]) / st.median(x[1] for x in d[(t, "one", s)]) for s in range(1, 13)]
    for s in range(12): g[s].append(r[s])
    print(f"{t:11} cycles {100 * (st.mean(r) - 1):+6.2f}% ±{100 * st.stdev(r) / 12 ** .5:.2f}  from {100 * (min(r) - 1):+.1f} to {100 * (max(r) - 1):+.1f}%   instructions {100 * (st.mean(i) - 1):+.2f}%   M cycles {st.mean(st.median(x[0] for x in d[(t, 'one', s)]) for s in range(1, 13)) / 1e6:.0f}")
gm = [math.exp(sum(map(math.log, g[s])) / 5) for s in range(12)]; print(f"{'all five':11} cycles {100 * (st.mean(gm) - 1):+6.2f}% ±{100 * st.stdev(gm) / 12 ** .5:.2f}  from {100 * (min(gm) - 1):+.1f} to {100 * (max(gm) - 1):+.1f}%")
