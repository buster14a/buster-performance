import sys, re, glob, statistics, collections
# summ-rounds.py RESULTS: the generator stage's counters by arm, for each set of rounds this record compares in. For an
# arm, each placement's median over its runs (and its least cycles), then the mean over placements; the difference to
# main's ("base") in the same rounds.
root = sys.argv[1]
def load(dirs):
    rows = collections.defaultdict(lambda: collections.defaultdict(list))
    for d in dirs:
        for path in glob.glob(root + '/' + d + '/*.out'):
            m = re.match(r'(.*)-p(\d+)-r(\d+)\.out', path.split('/')[-1])
            text = open(path, errors='replace').read()
            g = re.search(r'median-counters codegen cycles (\d+) instructions (\d+) branch-misses (\d+) l1d-read-misses (\d+) stalled-frontend (\d+)', text)
            p = re.search(r'median-counters preprocess cycles (\d+) instructions (\d+)', text)
            if m and g and 'exit 0' in text:
                rows[m.group(1)][int(m.group(2))].append(tuple(int(x) for x in g.groups()) + (int(p.group(1)),))
    return rows
names = ['cycles', 'instructions', 'branch-misses', 'l1d-read-misses', 'stalled-frontend', 'preprocess cycles']
sets = [(['r5', 'r6'], ['base', 'w9']), (['r2'], ['base', 'w1', 'w4', 'fa', 'fb']), (['r3'], ['base', 'w1', 'w5', 'w6']),
        (['r4'], ['base', 'w6', 'w7']), (['r5'], ['base', 'w6', 'w9', 'w10'])]
for dirs, arms in sets:
    rows = load(dirs)
    print('== rounds', '+'.join(dirs))
    res = {}
    for a in arms:
        if a not in rows:
            continue
        per = []
        for pad in sorted(rows[a]):
            v = rows[a][pad]
            per.append([statistics.median(x[i] for x in v) for i in range(6)] + [min(x[0] for x in v), len(v)])
        res[a] = [statistics.mean(x[i] for x in per) for i in range(7)] + [sum(x[7] for x in per), len(per)]
        fields = ' '.join(('%s %.0f K' % (names[i], res[a][i] / 1e3)) if i in (2, 3) else ('%s %.3f M' % (names[i], res[a][i] / 1e6)) for i in range(6))
        print('%-5s %s | least-cycles mean %.3f M | runs %d placements %d' % (a, fields, res[a][6] / 1e6, res[a][7], res[a][8]))
    for a in arms[1:]:
        if a in res:
            print('  %-5s - base: cycles %+.3f M (least %+.3f M), instructions %+.3f M, branch-misses %+.1f K, frontend stalls %+.3f M, preprocess %+.3f M' %
                  (a, (res[a][0] - res['base'][0]) / 1e6, (res[a][6] - res['base'][6]) / 1e6, (res[a][1] - res['base'][1]) / 1e6,
                   (res[a][2] - res['base'][2]) / 1e3, (res[a][4] - res['base'][4]) / 1e6, (res[a][5] - res['base'][5]) / 1e6))
