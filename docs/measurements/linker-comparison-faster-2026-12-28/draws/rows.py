# Compares two rule sets drawn by sim.c with BOOT: rows.py OLD.log NEW.log. Prints Markdown: the summary with 95% ranges over the drawings of
# the cells, and a line for each row.
import sys, collections, statistics as st
def load(path):
    rows = collections.OrderedDict()
    for line in open(path):
        w = line.split()
        if w and w[0] == 'boot': rows.setdefault(w[1], (int(w[3]), []))[1].append([float(x) for x in w[4:]])
    return rows
old, new = load(sys.argv[1]), load(sys.argv[2])
def mean(v): return sum(v) / len(v)
def span(v): v = sorted(v); n = len(v); return v[int(.025 * n)], v[min(n - 1, int(.975 * n))]
D = ('0', '1', '1.5', '2')
def pc(x, digits=1): return f'{100 * x:.{digits}f}%'
B = len(next(iter(old.values()))[1])
def stat(rows, f): vals = [f([r[1][b] for r in rows.values()]) for b in range(B)]; full = f([[mean([x[k] for x in r[1]]) for k in range(9)] for r in rows.values()]); return full, vals
print(f'{B} drawings of each row\'s cells\n')
print('| | Before | Now | Now less before |\n| --- | ---: | ---: | ---: |')
def line(name, f, digits=1, unit=pc):
    a, av = stat(old, f); b, bv = stat(new, f); d = [y - x for x, y in zip(av, bv)]; lo, hi = span(d)
    print(f'| {name} | {unit(a, digits)} | {unit(b, digits)} | {unit(b - a, digits)} [{unit(lo, digits)}, {unit(hi, digits)}] |')
minutes = lambda x, digits: f'{x:.0f} min'
line('Time for equal builds', lambda R: sum(r[8] for r in R) / 60, 0, minutes)
for k, d in enumerate(D): line(f'{d}% slower: passes, mean of the rows', lambda R: mean([r[k] for r in R]), 2)
for k, d in enumerate(D[1:], 1): line(f'{d}% slower: over 1%, mean of the rows', lambda R: mean([r[4 + k] for r in R]))
for k, d in enumerate(D[1:], 1): line(f'{d}% slower: undecided, mean of the rows', lambda R: mean([1 - r[k] - r[4 + k] for r in R]))
def product(R):
    p = 1
    for r in R: p *= r[0]
    return p
line('Equal builds: all rows pass, if independent', product, 0)
for k, d in enumerate(D[1:], 1): print(f'\nWorst row at {d}%: before {max((mean([x[k] for x in v[1]]), n) for n, v in old.items())}, now {max((mean([x[k] for x in v[1]]), n) for n, v in new.items())}')
print('\nShares of 4,000 comparisons in %: passes / over / undecided. In brackets the 95% range of the 1% column over the drawings of the cells.\n')
print('| Row | Cells | Equal, before | now | 1%, before | now | 1.5%, before | now | 2%, before | now |\n| --- | ---: ' + '| ---: ' * 8 + '|')
def cell(v, k, ranged=False):
    p, o = 100 * mean([x[k] for x in v]), 100 * mean([x[4 + k] for x in v]); s = f'{p:.1f} / {o:.1f} / {abs(100 - p - o):.1f}'
    if ranged: lo, hi = span([x[k] for x in v]); s += f' [{100 * lo:.0f}, {100 * hi:.0f}]'
    return s
for n in old: print(f'| `{n}` | {old[n][0]} | ' + ' | '.join(cell(v[n][1], k, k == 1) for k in range(4) for v in (old, new)) + ' |')
