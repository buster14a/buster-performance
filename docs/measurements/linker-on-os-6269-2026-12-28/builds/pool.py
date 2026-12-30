#!/usr/bin/env python3
# pool.py FILE...: the clean Release build over the rounds of several comparisons, by the formula of bench_times.c (times_result). FILE is a
# comparison's samples: its raw files one after the other.
import math, re, sys
def student(n):  # the 97.5% point for n rounds, by bisection of the t distribution's integral
    v = n - 1; c = math.exp(math.lgamma((v + 1) / 2) - math.lgamma(v / 2)) / math.sqrt(v * math.pi)
    def cdf(t):
        k = 2000; h = t / k; f = lambda x: c * (1 + x * x / v) ** (-(v + 1) / 2)
        return 0.5 + h / 3 * (f(0) + f(t) + sum((4 if i % 2 else 2) * f(i * h) for i in range(1, k)))
    lo, hi = 1.0, 20.0
    for _ in range(60):
        mid = (lo + hi) / 2; lo, hi = (mid, hi) if cdf(mid) < 0.975 else (lo, mid)
    return lo
rounds = []
def show(name, some):
    for what, at in (("wall", 0), ("cpu", 1)):
        r = [sum(x[at] for x in v[1]) / sum(x[at] for x in v[0]) for v in some]; n = len(r); m = sum(r) / n
        reach = student(n) * math.sqrt(sum((x - m) ** 2 for x in r) / (n - 1) / n)
        print("%-24s %-4s %2d rounds  %+.2f%% (%+.2f to %+.2f)" % (name, what, n, 100 * (m - 1), 100 * (m - reach - 1), 100 * (m + reach - 1)))
for path in sys.argv[1:]:
    mine, cell = {}, []
    for line in open(path):
        b = re.fullmatch(r"build slot=\d head=(\d) wall=([\d.]+) cpu=([\d.]+)\n", line); e = re.search(r"cell=release-(\d+)-\d", line)
        if b: cell.append((int(b[1]), float(b[2]), float(b[3])))
        elif e:
            for s, w, c in cell: mine.setdefault(int(e[1]), ([], []))[s].append((w, c))
            cell = []
    whole = [v for _, v in sorted(mine.items()) if len(v[0]) == 2 and len(v[1]) == 2]
    show(path.split("/")[-2] if "/" in path else path, whole); rounds += whole
show("all", rounds)
