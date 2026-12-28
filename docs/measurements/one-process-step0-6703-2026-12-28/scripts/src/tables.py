#!/usr/bin/env python3
"""tables.py DIR NAME...: the record's tables from the holds DIR/NAME.{musl,lua}.{wall,count}.tsv. Median over all rounds, and the holds' own medians."""
import sys, statistics as S, collections
d, names = sys.argv[1], sys.argv[2:]
def load(c, m):
    rows = collections.OrderedDict()
    for n in names:
        head = None
        for l in open(f'{d}/{n}.{c}.{m}.tsv'):
            v = l.rstrip('\n').split('\t')
            if head is None: head = v; continue
            r = dict(zip(head, v)); r['hold'] = n; rows.setdefault(r['arm'], []).append(r)
    return rows
med = lambda rs, k: S.median(float(r[k]) for r in rs)
for c, title in (('musl', "musl, 1,336 files in 43 directories"), ('lua', 'Lua, 33 files')):
    w, k = load(c, 'wall'), load(c, 'count')
    print(f'### {title}\n\n| Arm | Runs | ms | Holds | To the last object | To the end | Fresh starts | M cycles, user | kernel | Page faults | Memory, MB |\n| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for a, rs in w.items():
        each = ', '.join(f'{med([r for r in rs if r["hold"] == n], "wall_ms"):.1f}' for n in names)
        own = med(rs, 'done_ms') > 0; q = k.get(a, [])
        cells = [f'`{a}`', str(len(rs)), f'{med(rs, "wall_ms"):.2f}', each, f'{med(rs, "last_obj_ms"):.2f}' if own else '', f'{med(rs, "done_ms"):.2f}' if own else '', f'{med(rs, "fresh"):.0f}' if own else '',
            f'{med(q, "cyc_u") / 1e6:.0f}' if q else '', f'{med(q, "cyc_k") / 1e6:.0f}' if q else '', f'{med(q, "faults"):,.0f}' if q else '', f'{med(rs, "rss_kb") / 1024:.0f}']
        print('| ' + ' | '.join(cells) + ' |')
    idle = max(float(r[f'cpu{i}']) for rs in w.values() for r in rs for i in range(8, 16)) / 1e6
    low = {a: min(float(r[f'cpu{i}']) for r in rs for i in range(8)) / 1e6 for a, rs in w.items()}; la = min(low, key=low.get)
    short = [r['arm'] for rs in k.values() for r in rs if float(r['running']) < .999]
    print(f'\nLeast work of one of the CPUs 0 to 7 in any run: {low[la]:.1f} M cycles (`{la}`). Most on one of 8 to 15: {idle:.1f} M cycles in one run. Counters that did not run all the time: {len(short)}.')
    p = '3.processes'; best = min((a for a in w if a.startswith('3.')), key=lambda a: med(w[a], 'wall_ms'))
    print(f'\nAgainst the best processes (`{best}`), hold by hold: ' + '; '.join(f'`{a}` ' + ', '.join(f'{(med([r for r in w[a] if r["hold"] == n], "wall_ms") / med([r for r in w[best] if r["hold"] == n], "wall_ms") - 1) * 100:+.0f}%' for n in names) for a in w if a in ('4.candidate', '4.candidate.pin', 'd.cheap', 'd.dirs', '4.unmapping')) + '\n')
