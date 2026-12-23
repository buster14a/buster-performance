"""X0.1's tables from time.sh's output. usage: report.py OUT_DIR > results.md

Text is lexing, interning, preprocessing and structure, in user cycles. A unit's figure at a placement is the median of its
runs; the tables give the mean of the eight placements and, for the rate, the lowest and highest placement.
"""
import collections
import glob
import os
import re
import statistics
import sys

STAGES = ['lex', 'intern', 'pp', 'structure']
SETS = {'A': ['cycles', 'instructions', 'mispredicts', 'opcache', 'l1i'], 'B': ['cycles', 'instructions', 'l2', 'l3', 'dram']}
C_UNITS = ['sqlite3.c', 'raddbg_main.c', 'radbin_main.c']


def read_stages(directory):
    runs = collections.defaultdict(list)  # (unit, pad) -> [{'stage': {counter: n}, 'tokens': n, ...}]
    lowest = 100.0
    for path in glob.glob(os.path.join(directory, 'stages-*.txt')):
        run = None
        for line in open(path):
            word = line.rstrip('\n').split('\t')
            if line.startswith('= '):
                _, unit, pad, events, _ = line.split()
                run = {'set': events}
                runs[unit, int(pad)].append(run)
            elif word[0] in STAGES + ['other', 'tape']:
                run[word[0]] = dict(zip(SETS[run['set']], map(int, word[1:])))
            elif word[0] == 'running':
                lowest = min(lowest, float(word[1]))
            elif word[0] == 'tokens':
                run.update({word[i]: int(word[i + 1]) for i in range(0, len(word), 2)})
            elif not line.startswith('#'):
                sys.exit(f'{path}: {line}')
    return runs, lowest


def median(runs, counter, stages=STAGES):
    values = [sum(r[s][counter] for s in stages) for r in runs if counter in SETS[r['set']]]
    return statistics.median(values)


def main():
    runs, lowest = read_stages(sys.argv[1])
    pads = sorted({p for _, p in runs})
    units = [u for u in dict.fromkeys(u for u, _ in runs) if not u.startswith('empty')]
    cxx = [u for u in units if u not in C_UNITS]
    tokens = {u: runs[u, 0][0]['tokens'] for u in units}
    count = len(runs[units[0], 0])
    print(f'{count} runs a unit at each of {len(pads)} placements. The counters ran {lowest:.2f}% of the time.\n')

    def over(unit, counter, stages=STAGES):
        return [median(runs[unit, p], counter, stages) for p in pads]

    def row(name, members):
        n = sum(tokens[u] for u in members)
        cycles = [sum(median(runs[u, p], 'cycles') for u in members) / n for p in pads]
        cells = [statistics.mean(cycles), min(cycles), max(cycles)]
        stage = [sum(statistics.mean(over(u, 'cycles', [s])) for u in members) / n for s in STAGES]
        other = {c: sum(statistics.mean(over(u, c)) for u in members) / n for c in ('instructions', 'mispredicts', 'opcache', 'l1i', 'l2', 'l3', 'dram')}
        model = other['instructions'] / 4 + 28 * other['mispredicts']
        print(f'| {name} | {n:,} | **{cells[0]:.1f}** | {cells[1]:.1f} to {cells[2]:.1f} | ' + ' | '.join(f'{x:.1f}' for x in stage)
              + f' | {other["instructions"]:.0f} | {other["mispredicts"]:.2f} | {model:.1f} |')
        return cells[0], other

    head = '| Unit | Tokens | Cycles a token | Placements | Lex | Intern | Preprocess | Structure | Instructions | Mispredicts | Model |'
    print(head + '\n|' + ' --- |' + ' ---: |' * 10)
    for u in cxx:
        row(f'`{u}`', [u])
    row('**All 17 C++ units**', cxx)
    for u in C_UNITS:
        row(f'`{u}`', [u])
    print('\nThe model is instructions / 4 + 28 cycles a mispredict.\n')

    print('| Unit | Op-cache misses | L1I misses | Fills from L2 | From L3 | From memory | Tape: append and link, cycles |\n|' + ' --- |' + ' ---: |' * 6)
    for u in units:
        n = tokens[u] / 1000
        cells = [statistics.mean(over(u, c)) / n for c in ('opcache', 'l1i', 'l2', 'l3', 'dram')]
        tape = statistics.mean(over(u, 'cycles', ['tape'])) / tokens[u]
        print(f'| `{u}` | ' + ' | '.join(f'{x:,.0f}' if x >= 10 else f'{x:.1f}' for x in cells) + f' | {tape:.1f} |')
    print('\nMisses and fills are for 1,000 tokens.\n')

    print('| clang\'s extra C++ macros alone | Cycles |\n| --- | ---: |')
    for std in (17, 20, 23):
        print(f'| C++{std} | {statistics.mean(over(f"empty{std}", "cycles")):,.0f} |')
    print()

    kernel = collections.defaultdict(lambda: collections.defaultdict(list))
    for path in sorted(glob.glob(os.path.join(sys.argv[1], 'whole-*.txt'))):
        for line in open(path):
            f = line.split(',')
            if line.startswith('= '):
                name = line.split()[1]
            elif not line.startswith('#'):
                kernel[name][f[2]].append(float(f[0]))
                if f[2] == 'cycles:u':
                    kernel[name]['ns'].append(float(f[4]))
    spread = {u: (min(kernel[u]['cycles:u']), max(kernel[u]['cycles:u'])) for u in kernel}
    kernel = {u: {k: statistics.mean(v) for k, v in kernel[u].items()} for u in kernel}
    files = {}
    listed = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'files.tsv')
    if os.path.exists(listed):
        files = {f[0]: (int(f[1]), int(f[2])) for f in (l.split('\t') for l in open(listed)) if f[1].isdigit()}
    clang = collections.defaultdict(dict)
    for path in glob.glob(os.path.join(sys.argv[1], 'clang-*.txt')):
        for line in open(path):
            if line.startswith('= '):
                _, name, mode = line.split()
            elif not line.startswith('#') and 'cycles:u' in line:
                clang[name][mode] = float(line.split(',')[4]) / 1e6
    n = sum(tokens[u] for u in cxx)
    both = [sum(spread[u][i] for u in cxx) / n for i in (0, 1)]
    print(f'Whole processes without stage counters, all 17 C++ units together: {sum(kernel[u]["cycles:u"] for u in cxx) / n:.1f} user cycles a token '
          f'(each unit at its fastest and slowest placement: {both[0]:.1f} to {both[1]:.1f}), with start-up, the tape and opening files.\n')
    print('| Unit | Files | MB read | User, cycles a token | User, M cycles | Kernel, M cycles | Page faults | Whole process, ms | clang `-fsyntax-only`, ms | clang `-O0 -c`, ms |\n|' + ' --- |' + ' ---: |' * 9)
    for u in units:
        k = kernel[u]
        n, size = files.get(u, (0, 0))
        c = clang.get(u, {})
        print(f'| `{u}` | {n or ""} | {size / 1e6:.2f} | {k["cycles:u"] / tokens[u]:.1f} | {k["cycles:u"] / 1e6:.1f} | {k["cycles:k"] / 1e6:.1f} | {k["page-faults"]:,.0f} | {k["ns"] / 1e6:.2f} | '
              + ' | '.join(f'{c[m]:,.0f}' if m in c else '' for m in ('-fsyntax-only', '-O0')) + ' |')


main()
