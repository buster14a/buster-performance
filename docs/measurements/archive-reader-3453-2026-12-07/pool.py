#!/usr/bin/env python3
# The gate over several placements: python3 pool.py ROUNDS_DIRECTORY... prints, a placement, how many archives the
# one reader is above main's and above main's member-at-a-time reader on, and, an archive, the geometric mean over
# the placements of its ratios, with the archives whose mean is above 1.
import glob, math, os, statistics, sys

def medians(directory):
    cycles = {}
    status = {}
    for path in sorted(glob.glob(os.path.join(directory, 'r*.log'))):
        for line in open(path):
            parts = line.split()
            if len(parts) != 7 or parts[0] not in ('am', 'as', 'an'):
                continue
            cycles.setdefault(parts[1], {}).setdefault(parts[0], []).append(float(parts[5]))
            status.setdefault(parts[1], {})[parts[0]] = parts[2]
    result = {}
    for archive, by in cycles.items():
        if len(by) == 3 and status[archive]['an'] == 'read':
            result[archive] = {c: statistics.median(v) for c, v in by.items()}
    return result

def main():
    placements = [(d, medians(d)) for d in sys.argv[1:]]
    archives = sorted(set.intersection(*[set(m) for _, m in placements]))
    print('| Placement | Archives | Above main | Above a member at a time | Ratio to main: least, median, most | To a member at a time |')
    print('| --- | ---: | ---: | ---: | --- | --- |')
    for directory, m in placements:
        to_main = sorted(m[a]['an'] / m[a]['am'] for a in archives)
        to_scalar = sorted(m[a]['an'] / m[a]['as'] for a in archives)
        print('| %s | %d | %d | %d | %.3f, %.3f, %.3f | %.3f, %.3f, %.3f |' % (directory, len(archives), sum(r > 1 for r in to_main), sum(r > 1 for r in to_scalar),
              to_main[0], statistics.median(to_main), to_main[-1], to_scalar[0], statistics.median(to_scalar), to_scalar[-1]))
    pooled_main = {}
    pooled_scalar = {}
    always = []
    for a in archives:
        ratios = [m[a]['an'] / m[a]['am'] for _, m in placements]
        pooled_main[a] = math.exp(sum(math.log(r) for r in ratios) / len(ratios))
        ratios_scalar = [m[a]['an'] / m[a]['as'] for _, m in placements]
        pooled_scalar[a] = math.exp(sum(math.log(r) for r in ratios_scalar) / len(ratios_scalar))
        if all(r > 1 for r in ratios):
            always.append(a)
    above = sorted(((r, a) for a, r in pooled_main.items() if r > 1), reverse=True)
    above_scalar = sorted(((r, a) for a, r in pooled_scalar.items() if r > 1), reverse=True)
    values = sorted(pooled_main.values())
    print()
    print('over the placements: %d archives; mean ratio to main above 1 at %d, above 1.01 at %d, above 1.02 at %d; least %.3f, median %.3f, most %.3f' % (
        len(archives), len(above), sum(r > 1.01 for r, _ in above), sum(r > 1.02 for r, _ in above), values[0], statistics.median(values), values[-1]))
    print('above main at every placement: %d: %s' % (len(always), ' '.join(always)))
    for ratio, archive in above:
        print('above main: %.3f %s (%s)' % (ratio, archive, ' '.join('%.3f' % (m[archive]['an'] / m[archive]['am']) for _, m in placements)))
    for ratio, archive in above_scalar:
        print('above member at a time: %.3f %s (%s)' % (ratio, archive, ' '.join('%.3f' % (m[archive]['an'] / m[archive]['as']) for _, m in placements)))

main()
