import math, statistics as st, sys
# pooled.py DIR...: speedtest1's per-padding 100 ln(head / base) of cycles and task-clock from each campaign's
# analysis.txt (analyze.c's table), pooled over the campaigns: mean, sd, a 95% t interval, and how many cells are slower.
cyc, tc = [], []
for d in sys.argv[1:]:
    for ln in open(d + '/analysis.txt'):
        p = ln.split()
        if len(p) == 10 and p[0].isdigit():
            cyc.append(float(p[3]))
            tc.append(float(p[6]))
for name, v in (('cycles', cyc), ('task-clock', tc)):
    n = len(v); m = st.mean(v); se = st.stdev(v) / math.sqrt(n)
    print(f'{name}: {n} cells, mean {m:+.3f}% (se {se:.3f}, 95% {m - 1.985 * se:+.2f} to {m + 1.985 * se:+.2f}), slower at {sum(1 for a in v if a > 0)} of {n}')
