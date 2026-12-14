# summ_stage.py: run.sh's stage runs (results/stage-ARM-TURN.out) summed: each run's front and generator stages, and
# their medians over the turns.
import glob, re, statistics
rows = {}
for name in ('base', 'head'):
    for f in sorted(glob.glob('stage-%s-*.out' % name)):
        t = open(f).read()
        pre = re.search(r'median-counters preprocess cycles (\d+) instructions (\d+) branch-misses (\d+)', t)
        cg = re.search(r'median-counters codegen cycles (\d+)', t)
        sha = re.search(r'^([0-9a-f]{16})', t, re.M).group(1)
        rows.setdefault(name, []).append((int(pre.group(1)), int(pre.group(2)), int(pre.group(3)), int(cg.group(1)), sha))
for name, r in rows.items():
    print('%s: %d runs, objects %s' % ('main' if name == 'base' else 'change', len(r), sorted(set(x[4] for x in r))))
    print('  front cycles, median %.0f (%d..%d); instructions %.0f; mispredicted %.0f; generator cycles, median %.0f' % (
        statistics.median(x[0] for x in r), min(x[0] for x in r), max(x[0] for x in r), statistics.median(x[1] for x in r),
        statistics.median(x[2] for x in r), statistics.median(x[3] for x in r)))
b, h = rows['base'], rows['head']
for i, what in ((0, 'front cycles'), (1, 'front instructions'), (3, 'generator cycles')):
    mb = statistics.median(x[i] for x in b); mh = statistics.median(x[i] for x in h)
    print('%s: %+.0f (%+.3f%%)' % (what, mh - mb, 100 * (mh - mb) / mb))
