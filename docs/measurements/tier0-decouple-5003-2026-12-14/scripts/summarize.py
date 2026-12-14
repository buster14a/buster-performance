# summarize.py PAIRS.tsv... : per mode, each arm's median cycles:u, instructions:u and task-clock (ms), and the median of
# the rounds' head/base ratios.
import sys, statistics, collections
for path in sys.argv[1:]:
    rows = collections.defaultdict(dict)
    mode = None
    for line in open(path):
        f = line.rstrip('\n').split('\t')
        if len(f) < 6: continue
        mode, i, arm = f[0], int(f[1]), f[2]
        rows[i][arm] = (float(f[3]), float(f[4]), float(f[5]))
    names = ('cycles:u', 'instructions:u', 'task-clock ms')
    print(f"## {mode} ({len(rows)} rounds)")
    print("| counter | main median | branch median | median ratio | ratio range |")
    print("| --- | ---: | ---: | ---: | ---: |")
    for k, n in enumerate(names):
        b = [r['base'][k] for r in rows.values() if 'base' in r and 'head' in r]
        h = [r['head'][k] for r in rows.values() if 'base' in r and 'head' in r]
        ratios = [hh / bb for bb, hh in zip(b, h)]
        fmt = (lambda x: f"{x:,.3f}") if k == 2 else (lambda x: f"{x:,.0f}")
        print(f"| {n} | {fmt(statistics.median(b))} | {fmt(statistics.median(h))} | {statistics.median(ratios):.4f} | {min(ratios):.4f}–{max(ratios):.4f} |")
    print()
