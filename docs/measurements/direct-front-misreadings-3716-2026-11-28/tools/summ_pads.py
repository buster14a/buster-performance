# summ_pads.py: the placement rounds (results/pads-ARM-pPAD-rROUND.out) summed: each placement's least front-stage cycles
# over its rounds, the mean over placements, and the median instructions and mispredictions.
import glob, re, statistics
data = {}
for f in glob.glob('pads-*-p*-r*.out'):
    m = re.match(r'pads-(base|head)-p(\d+)-(r\d+)\.out', f)
    arm, pad = m.group(1), int(m.group(2))
    t = open(f).read()
    pre = re.search(r'median-counters preprocess cycles (\d+) instructions (\d+) branch-misses (\d+)', t)
    cg = re.search(r'median-counters codegen cycles (\d+) instructions (\d+)', t)
    sha = re.search(r'^([0-9a-f]{16})', t, re.M).group(1)
    data.setdefault((arm, pad), []).append((int(pre.group(1)), int(pre.group(2)), int(pre.group(3)), int(cg.group(1)), sha))
pads = sorted(set(p for _, p in data))
print('objects:', sorted(set(x[4] for v in data.values() for x in v)), 'runs:', sum(len(v) for v in data.values()))
print('  pad | front cycles, least: main  change  difference | generator cycles, least: main  change')
least = {'base': [], 'head': []}
gen = {'base': [], 'head': []}
for p in pads:
    b = min(x[0] for x in data[('base', p)]); h = min(x[0] for x in data[('head', p)])
    bc = min(x[3] for x in data[('base', p)]); hc = min(x[3] for x in data[('head', p)])
    least['base'].append(b); least['head'].append(h); gen['base'].append(bc); gen['head'].append(hc)
    print('%5d | %10d %10d %+9d (%+.2f%%) | %10d %10d' % (p, b, h, h - b, 100.0 * (h - b) / b, bc, hc))
mb = statistics.mean(least['base']); mh = statistics.mean(least['head'])
print('front, mean of the placements\' least: main %.0f, change %.0f, %+.0f (%+.2f%%)' % (mb, mh, mh - mb, 100 * (mh - mb) / mb))
print('front, the placements\' range: main %d..%d, change %d..%d' % (min(least['base']), max(least['base']), min(least['head']), max(least['head'])))
gb = statistics.mean(gen['base']); gh = statistics.mean(gen['head'])
print('generator, mean of the placements\' least: main %.0f, change %.0f, %+.0f (%+.2f%%)' % (gb, gh, gh - gb, 100 * (gh - gb) / gb))
med = lambda arm, i: statistics.median(x[i] for (a, p), v in data.items() if a == arm for x in v)
print('front, median instructions: main %.0f, change %.0f, %+.0f; mispredicted: main %.0f, change %.0f' % (med('base', 1), med('head', 1), med('head', 1) - med('base', 1), med('base', 2), med('head', 2)))
