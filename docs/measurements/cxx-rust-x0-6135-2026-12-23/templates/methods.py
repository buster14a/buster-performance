"""X0.2's comparison from time.sh's output. usage: methods.py OUT_DIR > results.md

A figure is the median of a placement's runs, then the mean over the eight placements.
"""
import collections
import glob
import os
import statistics
import sys

# The plan's budget, M cycles: the default total, cold and after a header image, where the plan gives one.
BUDGET = {'containers': (46.3, 7.2), 'llvm': (87.3, 3.0)}
PASSES = ['declarations', 'definitions', 'plain', 'class-instances', 'function-instances']
NAMES = {'read': 'read again', 'side': 'side table', 'tape': 'template tape'}


def read(directory):
    data = collections.defaultdict(lambda: collections.defaultdict(list))
    counts = {}
    tokens = {}
    lowest = 100.0
    for path in glob.glob(os.path.join(directory, 'read-*.txt')):
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if line.startswith('= '):
                _, unit, method, mode, events, pad, _ = line.split()
            elif f[0] in PASSES + ['together', 'first']:
                data[unit, method, mode, events, f[0]][int(pad)].append([int(x) for x in f[2:]])
                tokens[unit, method, mode, f[0]] = int(f[1])
            elif f[0] == 'counts':
                counts[unit, method, mode] = dict(x.split('=') for x in f[1:])
                lowest = min(lowest, float(counts[unit, method, mode]['running']))
    return data, tokens, counts, lowest


def main():
    data, tokens, counts, lowest = read(sys.argv[1])
    units = [u for u in ('containers', 'regex', 'ranges', 'llvm', 'json') if any(k[0] == u for k in data)]

    def pads(unit, method, mode, events, name, counter):
        # Cycles are counted with either set of events: both count, so that no arm's figure hangs on its place in a round.
        sets = ['A', 'B'] if counter == 0 and (unit, method, mode, 'B', name) in data else [events]
        return {p: statistics.median(r[counter] for e in sets for r in data[unit, method, mode, e, name][p]) for p in data[unit, method, mode, sets[0], name]}

    def mean(*key):
        return statistics.mean(pads(*key).values())

    count = len(next(iter(data[units[0], 'read', 'cold', 'A', 'declarations'].values())))
    print(f'{count} runs at each of {len(data[units[0], "read", "cold", "A", "declarations"])} placements. The counters ran {lowest:.2f}% of the time.\n')

    print('## Rates of reading\n')
    print('| Unit | Pass | Tokens | Cycles a token | Placements | Instructions | Mispredicts | Op-cache misses | L1I misses | From L2 | From L3 | Memory |')
    print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for unit in units:
        for name in PASSES:
            key = (unit, 'read', 'cold')
            n = tokens[unit, 'read', 'cold', name]
            each = [v / n for v in pads(*key, 'A', name, 0).values()]
            a = [mean(*key, 'A', name, c) / n for c in (1, 2, 3, 4)]
            b = [1000 * mean(*key, 'B', name, c) / n for c in (2, 3, 4)]
            print(f'| `{unit}` | {name} | {n:,} | **{statistics.mean(each):.1f}** | {min(each):.1f} to {max(each):.1f} | {a[0]:.0f} | {a[1]:.2f} | {a[2]:.2f} | {a[3]:.2f} | '
                  + ' | '.join(f'{x:.0f}' for x in b) + ' |')
    print('\nThe last three are fills for 1,000 tokens.\n')

    print('## The ceiling: what instantiating by reading again costs\n')
    print('| Unit | When | Classes | Their members, M cycles | Functions | Their bodies, M cycles | Together | Settled calls | At 1,000 cycles each | Plan\'s budget | Share | With the charge |')
    print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for unit in units:
        for mode, which in (('cold', 0), ('image', 1)):
            c = counts[unit, 'read', mode]
            classes = mean(unit, 'read', mode, 'A', 'class-instances', 0) / 1e6
            functions = mean(unit, 'read', mode, 'A', 'function-instances', 0) / 1e6
            chosen = int(c['chosen']) / 1000
            total = BUDGET.get(unit, (None, None))[which]
            share = f'{100 * (classes + functions) / total:.1f}%' if total else ''
            charged = f'{100 * (classes + functions + chosen) / (total + chosen):.1f}%' if total else ''
            print(f'| `{unit}` | {"cold" if mode == "cold" else "after an image"} | {int(c["class_instances"]):,} | {classes:.2f} | {int(c["function_instances"]):,} | {functions:.2f} | '
                  f'{classes + functions:.2f} | {int(c["chosen"]):,} | {chosen:.2f} | {total if total else ""} | {share} | {charged} |')

    print('\n## The three methods, M cycles\n')
    print('| Unit | When | Method | Definitions | Classes | Functions | All three | Against reading again | Worst placement | Share of the budget saved |')
    print('| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for unit in units:
        for mode, which in (('cold', 0), ('image', 1)):
            totals = {}
            for method in NAMES:
                # After an image the definitions are in it: only the unit's own instantiations count. What a method adds to
                # reading the declarations is counted with the definitions.
                parts = [pads(unit, method, mode, 'A', name, 0) for name in PASSES]
                base = [pads(unit, 'read', mode, 'A', name, 0) for name in PASSES]
                shown = []
                each = {}
                for p in parts[0]:
                    extra = parts[0][p] - base[0][p] if mode == 'cold' else 0
                    definitions = parts[1][p] + extra if mode == 'cold' else 0
                    each[p] = (definitions, parts[3][p], parts[4][p])
                shown = [statistics.mean(v[i] for v in each.values()) / 1e6 for i in range(3)]
                totals[method] = {p: sum(v) for p, v in each.items()}
                ratio = statistics.mean(totals[method].values()) / statistics.mean(totals['read'].values())
                worst = max(totals[method][p] / totals['read'][p] for p in totals[method])
                saved = (statistics.mean(totals['read'].values()) - statistics.mean(totals[method].values())) / 1e6
                total = BUDGET.get(unit, (None, None))[which]
                print(f'| `{unit}` | {"cold" if mode == "cold" else "after an image"} | {NAMES[method]} | {shown[0]:.2f} | {shown[1]:.2f} | {shown[2]:.2f} | {sum(shown):.2f} | '
                      f'{ratio:.2f} | {worst:.2f} | {f"{100 * saved / total:.1f}%" if total and method != "read" else ""} |')

    print('\n## What each method keeps and moves\n')
    print('| Unit | Method | Entries kept | Side records | Members\' types | KiB kept | Loads, M | Stores, M | Instantiated entries | Of them waiting | Their values filled in | KiB kept an instantiation |')
    print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for unit in units:
        for method in NAMES:
            c = {k: v for k, v in counts[unit, method, 'cold'].items()}
            entries = int(c['entries_defined'])
            sides = int(c['sides'])
            kept = int(c['kept_types'])
            template_tokens = tokens[unit, method, 'cold', 'definitions']
            size = entries * 9 + sides * 32 + (template_tokens * 4 if method == 'side' else 0) + kept * 4
            moves = ['', '']
            if data.get((unit, method, 'cold', 'M', 'definitions')):
                names = ['definitions', 'class-instances', 'function-instances']
                loads = sum(mean(unit, method, 'cold', 'M', n, 2) + mean(unit, method, 'cold', 'M', n, 4) for n in names)
                stores = sum(mean(unit, method, 'cold', 'M', n, 3) + mean(unit, method, 'cold', 'M', n, 4) for n in names)
                moves = [f'{loads / 1e6:.1f}', f'{stores / 1e6:.1f}']
            instances = int(c['class_instances']) + int(c['function_instances'])
            print(f'| `{unit}` | {NAMES[method]} | {entries:,} | {sides:,} | {kept:,} | {size / 1024:.0f} | {moves[0]} | {moves[1]} | {int(c["entries_reread"]):,} | '
                  f'{int(c["waiting_copied"]) if method == "tape" else ""} | {int(c["filled"]) if method == "tape" else ""} | {size / 1024 / instances:.2f} |')

    print('\n## Binding a definition\'s names, declarations and definitions together\n')
    print('| Unit | At the definition, M cycles | Later, with a limit | Later against at the definition | Worst and best placement |')
    print('| --- | ---: | ---: | ---: | ---: |')
    for unit in units:
        a = pads(unit, 'read', 'bind-eager', 'A', 'together', 0)
        b = pads(unit, 'read', 'bind-late', 'A', 'together', 0)
        ratio = [b[p] / a[p] for p in a]
        print(f'| `{unit}` | {statistics.mean(a.values()) / 1e6:.2f} | {statistics.mean(b.values()) / 1e6:.2f} | {statistics.mean(ratio):.3f} | {max(ratio):.3f}, {min(ratio):.3f} |')


main()
