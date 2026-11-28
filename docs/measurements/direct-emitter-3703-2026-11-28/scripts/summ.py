import sys, re, glob, statistics, collections
# summ.py DIR: the generator's (codegen) stage median cycles and instructions by arm and placement, from DIR's
# NAME-pPAD-rROUND.out files; each arm's mean over placements, and the difference to the first arm.
d = sys.argv[1]
rows = collections.defaultdict(lambda: collections.defaultdict(list))
for path in sorted(glob.glob(d + '/*.out')):
    m = re.match(r'(.*)-p(\d+)-r(\d+)\.out', path.split('/')[-1])
    if not m: continue
    name, pad = m.group(1), int(m.group(2))
    text = open(path, errors='replace').read()
    g = re.search(r'median-counters codegen cycles (\d+) instructions (\d+) branch-misses (\d+)', text)
    pp = re.search(r'median-counters preprocess cycles (\d+) instructions (\d+)', text)
    ok = 'exit 0' in text and 'status 0' in text
    if g and ok: rows[name][pad].append((int(g.group(1)), int(g.group(2)), int(g.group(3)), int(pp.group(1))))
    elif not ok: print('FAILED', path)
names = list(rows)
order = [n for n in (sys.argv[2:] or names) if rows.get(n)]
means = {}
for n in order:
    cyc = []; ins = []
    line = []
    for pad in sorted(rows[n]):
        v = rows[n][pad]
        c = min(x[0] for x in v); i = statistics.median(x[1] for x in v)
        cyc.append(c); ins.append(i)
        line.append('p%d %.2f' % (pad, c / 1e6))
    means[n] = (statistics.mean(cyc), statistics.mean(ins), statistics.median(cyc))
    print('%-12s gen M cycles (least of rounds) %s | mean %.3f median %.3f | instr %.3f M' % (n, ' '.join(line), means[n][0] / 1e6, means[n][2] / 1e6, means[n][1] / 1e6))
b = order[0]
for n in order[1:]:
    print('%-12s vs %s: cycles %+.3f M (mean of placements), %+.3f M (median), instructions %+.3f M' % (n, b, (means[n][0] - means[b][0]) / 1e6, (means[n][2] - means[b][2]) / 1e6, (means[n][1] - means[b][1]) / 1e6))
