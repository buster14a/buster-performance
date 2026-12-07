#!/usr/bin/env python3
# The gate's table: python3 summary.py ROUNDS_DIRECTORY... prints, an archive, the median over the rounds of each
# compiler's cycles a read (am: main's reader; as: main's member-at-a-time reader alone; an: the one reader), the
# ratios, and what is above 1.
import glob, os, statistics, sys

def main():
    cycles = {}
    facts = {}
    for directory in sys.argv[1:]:
        for path in sorted(glob.glob(os.path.join(directory, 'r*.log'))):
            for line in open(path):
                parts = line.split()
                if len(parts) != 7 or parts[0] not in ('am', 'as', 'an'):
                    continue
                compiler, archive, status, members, symbols, c, i = parts
                cycles.setdefault(archive, {}).setdefault(compiler, []).append(float(c))
                facts.setdefault(archive, {})[compiler] = (status, int(members), int(symbols), float(i))
    rows = []
    for archive in cycles:
        if any(c not in cycles[archive] for c in ('am', 'as', 'an')):
            continue
        m = {c: statistics.median(cycles[archive][c]) for c in ('am', 'as', 'an')}
        status = {c: facts[archive][c][0] for c in ('am', 'as', 'an')}
        rows.append((archive, facts[archive]['an'][1], facts[archive]['an'][2], status, m, {c: facts[archive][c][3] for c in m}))
    rows.sort(key=lambda r: (os.path.dirname(r[0]), r[1], r[2], r[0]))
    print('| Archive | Members | Index entries | Main | Main, a member at a time | One reader | / main | / member at a time |')
    print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    above_main = []
    above_scalar = []
    differ = []
    for archive, members, symbols, status, m, instructions in rows:
        if len(set(status.values())) != 1:
            differ.append((archive, status))
        if status['an'] != 'read':
            continue
        a = m['an'] / m['am']
        s = m['an'] / m['as']
        if a > 1.0:
            above_main.append((a, archive))
        if s > 1.0:
            above_scalar.append((s, archive))
        print('| `%s` | %d | %d | %.0f | %.0f | %.0f | %.3f | %.3f |' % (os.path.basename(archive), members, symbols, m['am'], m['as'], m['an'], a, s))
    read = [r for r in rows if r[3]['an'] == 'read']
    print()
    print('%d archives, %d read by the one reader; above main at %d, above the member-at-a-time reader at %d; statuses differ at %d' % (len(rows), len(read), len(above_main), len(above_scalar), len(differ)))
    for label, items in (('above main', above_main), ('above member at a time', above_scalar)):
        for ratio, archive in sorted(items, reverse=True)[:25]:
            print('%s: %.3f %s' % (label, ratio, archive))
    for archive, status in differ:
        print('statuses differ:', archive, status)
    if read:
        ratios_main = sorted(r[4]['an'] / r[4]['am'] for r in read)
        ratios_scalar = sorted(r[4]['an'] / r[4]['as'] for r in read)
        print('ratio to main: %.3f to %.3f, median %.3f; to member at a time: %.3f to %.3f, median %.3f' % (ratios_main[0], ratios_main[-1], statistics.median(ratios_main), ratios_scalar[0], ratios_scalar[-1], statistics.median(ratios_scalar)))

main()
