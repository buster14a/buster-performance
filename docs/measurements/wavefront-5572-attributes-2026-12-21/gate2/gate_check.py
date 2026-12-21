import csv, itertools, pathlib, random, re, statistics, sys
p = pathlib.Path(sys.argv[1])
def paired_interval(ratios):
    rng = random.Random(1214)
    n = len(ratios)
    samples = []
    for _ in range(2500):
        draws = []
        while len(draws) < n:
            start = rng.randrange(n)
            draws.extend(ratios[(start + j) % n] for j in range(4))
        samples.append(statistics.median(draws[:n]))
    samples.sort()
    return statistics.median(ratios), samples[62], samples[2437]
assert len((p/'outcomes.tsv').read_text().splitlines()) == 18
assert all(line.split()[-1] == '0' for line in (p/'outcomes.tsv').read_text().splitlines())
assert '23.1.4' in (p/'toolchain.txt').read_text()
groups = {}
with (p/'gate-summary.tsv').open('w') as f:
    w = csv.writer(f, delimiter='\t')
    w.writerow('corpus placement order state n base_ms candidate_ms median_pct lo_pct hi_pct'.split())
    for c, pad, order, st in itertools.product(('sqlite3', 'shell'), (0, 512, 1024), ('aa', 'ab', 'ba'), ('self', 'other')):
        raw = {}
        for l in (p/f'{c}-{pad}-{order}.raw').read_text().splitlines():
            if not l.startswith('sample '):
                continue
            x = dict(re.findall(r'(\w+)=(\S+)', l))
            if x['state'] == st:
                raw.setdefault(int(x['round']), {})[x['label']] = int(x['wall_ns'])
        assert sorted(raw) == list(range(1, 50)), (c, pad, order, st, len(raw))
        k = ('B', 'A') if order == 'ba' else ('A', 'B')
        a, b = zip(*((x[k[0]], x[k[1]]) for _, x in sorted(raw.items())))
        stats = paired_interval([(y/x - 1)*100 for x, y in zip(a, b)])
        groups.setdefault((c, order == 'aa'), []).append(stats)
        w.writerow([c, pad, order, st, len(a), statistics.median(a)/1e6, statistics.median(b)/1e6, *stats])
passed = True
for (c, aa), v in groups.items():
    lo = min(x[1] for x in v)
    hi = max(x[2] for x in v)
    good = hi < 1.0 and (not aa or lo > -1.0)
    passed &= good
    print(c, 'A/A' if aa else 'A/B & B/A', f'lower {lo:+.3f}% upper {hi:+.3f}%', 'within gate' if good else 'HOLD')
raise SystemExit(0 if passed else 1)
