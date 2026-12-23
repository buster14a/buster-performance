"""X0.2's ceiling from time.sh's output. usage: ceiling.py OUT_DIR

A figure is the median of a placement's runs, then the mean over the placements (lowest and highest beside it).
"""
import collections
import glob
import os
import statistics
import sys

# The plan's budget, M cycles: default total cold, and after a header image where the plan gives one.
BUDGET = {'containers': (46.3, 7.2), 'llvm': (87.3, 3.0)}
PASSES = ['declarations', 'definitions', 'plain', 'class-instances', 'function-instances']


def read(directory):
    data = collections.defaultdict(lambda: collections.defaultdict(list))
    counts = {}
    tokens = {}
    lowest = 100.0
    for path in glob.glob(os.path.join(directory, 'read-*.txt')):
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if line.startswith('= '):
                _, unit, mode, events, pad, _ = line.split()
            elif f[0] in PASSES:
                data[unit, mode, events, f[0]][int(pad)].append([int(x) for x in f[2:]])
                tokens[unit, mode, f[0]] = int(f[1])
            elif f[0] == 'counts':
                counts[unit, mode] = dict(x.split('=') for x in f[1:])
                lowest = min(lowest, float(counts[unit, mode]['running']))
    return data, tokens, counts, lowest


def figure(data, key, counter):
    pads = [statistics.median(run[counter] for run in runs) for runs in data[key].values()]
    return statistics.mean(pads), min(pads), max(pads)


def main():
    data, tokens, counts, lowest = read(sys.argv[1])
    units = list(dict.fromkeys(k[0] for k in data))
    print(f'The counters ran {lowest:.2f}% of the time.\n')
    print('| Unit | Pass | Tokens | Cycles a token | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | From L2 | From L3 | Memory | Without writing |')
    print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for unit in units:
        for name in PASSES:
            n = tokens[unit, 'cold', name]
            mean, low, high = figure(data, (unit, 'cold', 'A', name), 0)
            a = [figure(data, (unit, 'cold', 'A', name), c)[0] / n for c in (1, 2, 3, 4)]
            b = [1000 * figure(data, (unit, 'cold', 'B', name), c)[0] / n for c in (2, 3, 4)]
            dry = figure(data, (unit, 'cold', 'N', name), 0)[0] / n
            print(f'| `{unit}` | {name} | {n:,} | **{mean / n:.1f}** | {low / n:.1f} to {high / n:.1f} | {a[0]:.0f} | {a[1]:.2f} | {a[2]:.2f} | {a[3]:.2f} | '
                  + ' | '.join(f'{x:.0f}' for x in b) + f' | {dry:.1f} |')
    print('\nThe last three misses are fills for 1,000 tokens.\n')
    print('| Unit | When | Class members read again, M cycles | Function bodies, M cycles | Together | Settled calls | At 1,000 cycles each | Budget | Share | With the charge |')
    print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for unit in units:
        for mode, which in (('cold', 0), ('image', 1)):
            classes = figure(data, (unit, mode, 'A', 'class-instances'), 0)[0] / 1e6
            functions = figure(data, (unit, mode, 'A', 'function-instances'), 0)[0] / 1e6
            chosen = int(counts[unit, mode]['chosen'])
            total = BUDGET.get(unit, (None, None))[which]
            share = f'{100 * (classes + functions) / total:.1f}%' if total else ''
            charged = f'{100 * (classes + functions + chosen / 1000) / (total + chosen / 1000):.1f}%' if total else ''
            print(f'| `{unit}` | {"cold" if mode == "cold" else "after an image"} | {classes:.2f} | {functions:.2f} | {classes + functions:.2f} | {chosen:,} | {chosen / 1000:.2f} | '
                  f'{total if total else ""} | {share} | {charged} |')


main()
