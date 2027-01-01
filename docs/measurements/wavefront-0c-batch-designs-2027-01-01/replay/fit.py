#!/usr/bin/env python3
"""fit.py DIR [odd|even]: the tables of design.md from DIR/runs.tsv, as made by measure.sh, or from every other run of each input. A DIR without the
groups' runs gives the first table alone."""
import random, statistics, sys
from collections import defaultdict

base = sys.argv[1]
K = int(open(base + '/k').read())
runs = defaultdict(list)
for line in open(base + '/runs.tsv'):
    _, name, stage, cycles, instructions, misses = line.split()
    runs[name, stage].append((float(cycles), float(instructions), float(misses) / 1000))  # all in millions
if len(sys.argv) > 2:
    for got in runs.values():
        got[:] = got[sys.argv[2] == 'odd'::2]
pick = None  # a resampled list of the runs' places, or None for all


def value(name, stage, what):
    got = runs[name, stage]
    if pick is not None:
        got = [got[int(p * len(got))] for p in pick]
    return statistics.median(r[what] for r in got)


def step(one, other, what=0, stage='FUNC_BODY'):
    return value(one, stage, what) - value(other, stage, what)


groups = [(g, int(n), int(s), int(o)) for g, n, s, o in (l.split() for l in open(base + '/groups/groups.tsv'))]
functions, simple, other = (sum(g[i] for g in groups) for i in (1, 2, 3))


def solve(points):
    """least squares of cycles = a * simple + b * other"""
    ss = sum(s * s for s, o, y in points); so = sum(s * o for s, o, y in points); oo = sum(o * o for s, o, y in points)
    sy = sum(s * y for s, o, y in points); oy = sum(o * y for s, o, y in points)
    d = ss * oo - so * so
    return ((sy * oo - oy * so) / d, (oy * ss - sy * so) / d) if d else (float('nan'), float('nan'))


def fit(members):
    entry = [step('emptyfar_1', 'emptyfar_0') / functions, step(f'emptynear_{K}', f'emptynear_{K - 1}') / functions]
    first = [(s, o, step(f'far_{g}', 'far_0') - entry[0] * n) for g, n, s, o in members]
    last = [(s, o, step(f'near_{g}_{K}', f'near_{g}_{K - 1}') - entry[1] * n) for g, n, s, o in members]
    return entry, solve(first), solve(last)


print('rounds: %d to %d; %d functions, %d simple and %d other body tokens' % (min(map(len, runs.values())), max(map(len, runs.values())), functions, simple, other))
alone = value('alone', 'FUNC_BODY', 0)
far = step('far_1', 'far_0')
copied = step('farall_1', 'farall_0') if ('farall_1', 'FUNC_BODY') in runs else far
print('control: original alone %.3f M cycles in FUNC_BODY, a copy behind everything %.3f, ratio %.3f (wanted: 0.95 to 1.05)' % (alone, copied, copied / alone))
whole = ('farall_1', 'farall_0') if ('farall_1', 'FUNC_BODY') in runs else ('far_1', 'far_0')
share = step(*whole, 1) / value('alone', 'FUNC_BODY', 1)
print('the copied functions have %.3f of its instructions, so a copy costs %.3f of the original an instruction' % (share, copied / alone / share))
print('\nrun             M cycles  over first  M instr.  K mispred.  cycles saved a misprediction saved')
rows = [('first (far copy)', 'far_1', 'far_0'), ('64 behind', 'at64_1', 'at64_0'), ('8 behind', 'at8_1', 'at8_0')]
rows = [x for x in rows if (x[1], 'FUNC_BODY') in runs]
rows += [('run %d' % (j + 1), 'near_%d' % j, 'near_%d' % (j - 1)) for j in range(1, K + 1)]
missed = step('far_1', 'far_0', 2)
for label, a, b in rows:
    c, i, m = (step(a, b, w) for w in range(3))
    saved = '%.1f' % ((far - c) / (missed - m)) if missed - m > 0.001 else ''
    print('%-16s %7.3f %10.3f %10.3f %10.1f   %s' % (label, c, c / far, i, m * 1000, saved))
spread = [step(a, b, 1) for label, a, b in rows[1:]]
print('instructions of the later runs: within %.2f%% of each other' % (100 * (max(spread) / min(spread) - 1)))
e = [step('far_1', 'far_0', 0, 'ENCODE'), step(f'near_{K}', f'near_{K - 1}', 0, 'ENCODE')]
print('encoder, first and last run: %.3f and %.3f M cycles' % tuple(e))

if ('far_g00', 'FUNC_BODY') not in runs:
    sys.exit()
print('\ngroup  other%%   tokens a function   cycles a token, first and run %d   ratio   K mispred. left' % (K + 1))
for g, n, s, o in groups:
    a, b = step(f'far_{g}', 'far_0'), step(f'near_{g}_{K}', f'near_{g}_{K - 1}')
    print('%s   %5.1f %12.0f %18.1f %7.1f %15.3f %12.1f' % (g, 100 * o / (s + o), (s + o) / n, a * 1e6 / (s + o), b * 1e6 / (s + o), b / a,
                                                        1000 * step(f'near_{g}_{K}', f'near_{g}_{K - 1}', 2)))
small = [g for g in groups if g[0] != 'big']
entry, one, last = fit(small)
print('\ncycles                 first   run %d   ratio' % (K + 1))
for label, x, y in (('a simple token', one[0], last[0]), ('another token', one[1], last[1]), ('a function', entry[0], entry[1])):
    scale = 1e6
    print('%-20s %7.1f %7.1f %7.3f' % (label, x * scale, y * scale, y / x if x else float('nan')))
draws = []
for _ in range(2000):
    pick = [random.random() for _ in range(max(map(len, runs.values())))]
    _, x, y = fit([random.choice(small) for _ in small])
    if x[1] == x[1] and x[1] > 0:
        draws.append(y[1] / x[1])
pick = None
draws.sort()
low, high = draws[len(draws) // 20], draws[-len(draws) // 20]
ratio = last[1] / one[1]
verdict = 'prediction' if high <= 0.5 else 'work' if low >= 0.7 else 'not decided'
print('b%d / b1 = %.3f, 90%% interval %.3f to %.3f: %s' % (K + 1, ratio, low, high, verdict))
print('bound for perfect prediction of bodies: %.2f M cycles' % (far - step(f'near_{K}', f'near_{K - 1}')))
