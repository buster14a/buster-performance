# What the drawn comparisons of one set of rules say (sim.c with BOOT): one.py LOG... prints Markdown, a column for each log, with the 95%
# range over the drawings of the cells, and then all rows of the last one.
import sys, collections
def load(path):
    rows = collections.OrderedDict()
    for line in open(path):
        w = line.split()
        if w and w[0] == 'boot': rows.setdefault(w[1], (int(w[3]), []))[1].append([float(x) for x in w[4:]])
    return rows
logs = [load(p) for p in sys.argv[1:]]
mean = lambda v: sum(v) / len(v)
def span(v): v = sorted(v); n = len(v); return v[int(.025 * n)], v[min(n - 1, int(.975 * n))]
def stat(rows, f):
    n = len(next(iter(rows.values()))[1])
    return f([[mean([x[k] for x in r[1]]) for k in range(9)] for r in rows.values()]), [f([r[1][b] for r in rows.values()]) for b in range(n)]
def product(R):
    p = 1
    for r in R: p *= r[0]
    return p
minutes = lambda R: sum(r[8] for r in R) / 60
lines = [('Time for equal builds', minutes, lambda x: f'{x:.0f} min'), ('Equal builds: all rows pass, if independent', product, lambda x: f'{100 * x:.0f}%'),
         ('Comparisons of equal builds that pass, an hour of the machine', lambda R: product(R) / (minutes(R) / 60), lambda x: f'{x:.2f}')]
for k, d in enumerate(('0', '1', '1.5', '2')):
    lines.append((f'{d}% slower: passes, mean of the rows', lambda R, k=k: mean([r[k] for r in R]), lambda x: f'{100 * x:.2f}%'))
    lines.append((f'{d}% slower: over 1%, mean of the rows', lambda R, k=k: mean([r[4 + k] for r in R]), lambda x: f'{100 * x:.1f}%'))
print('| | ' + ' | '.join(sys.argv[1:]) + ' |\n| --- |' + ' ---: |' * len(logs))
for name, f, show in lines:
    print(f'| {name} | ' + ' | '.join('%s [%s, %s]' % (show(a), *map(show, span(v))) for a, v in (stat(r, f) for r in logs)) + ' |')
for p, rows in zip(sys.argv[1:], logs): print(f'\n{p}: worst row at 1%:', max((round(mean([x[1] for x in v[1]]), 4), n) for n, v in rows.items()), 'at 1.5%:', max((round(mean([x[2] for x in v[1]]), 5), n) for n, v in rows.items()), 'equal:', min((round(mean([x[0] for x in v[1]]), 4), n) for n, v in rows.items()))
print('\n| Row | Cells | Equal: passes / over / undecided | 1% | 1.5% | 2% | Seconds for equal builds |\n| --- | ---: ' + '| ---: ' * 5 + '|')
for n, (c, v) in logs[-1].items():
    cell = lambda k: '%.1f / %.1f / %.1f' % ((lambda p, o: (p, o, abs(100 - p - o)))(100 * mean([x[k] for x in v]), 100 * mean([x[4 + k] for x in v])))
    print(f'| `{n}` | {c} | ' + ' | '.join(cell(k) for k in range(4)) + f' | {mean([x[8] for x in v]):.0f} |')
