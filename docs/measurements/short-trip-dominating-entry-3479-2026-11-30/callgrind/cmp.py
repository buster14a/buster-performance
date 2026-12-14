# cmp.py BASE NEW: totals per workload and the functions whose instructions moved by >= 0.05 M
import sys, collections
from pathlib import Path
a, b = Path('/root/m') / sys.argv[1], Path('/root/m') / sys.argv[2]
th = float(sys.argv[3]) if len(sys.argv) > 3 else 50000
for w in ['speedtest1', 'tables', 'arithmetic', 'calls', 'strings', 'closures']:
    ta, tb = a / f'cap-{w}/total.txt', b / f'cap-{w}/total.txt'
    if not ta.exists() or not tb.exists(): continue
    x, y = int(ta.read_text()), int(tb.read_text())
    print(f'{w:12s} {x/1e6:10.2f} M {y/1e6:10.2f} M {100*(y-x)/x:+.3f}%')
def funcs(d, ws):
    c = collections.Counter()
    for w in ws:
        f = d / f'cap-{w}/functions.txt'
        if f.exists():
            for l in f.read_text().splitlines():
                p = l.split(None, 1)
                if len(p) == 2 and p[0].isdigit(): c[p[1]] += int(p[0])
    return c
for label, ws in [('speedtest1', ['speedtest1']), ('lua', ['tables', 'arithmetic', 'calls', 'strings', 'closures'])]:
    fa, fb = funcs(a, ws), funcs(b, ws)
    tot_a, tot_b = sum(fa.values()), sum(fb.values())
    if not tot_a or not tot_b: continue
    print(f'-- {label}: {tot_a/1e6:.2f} M -> {tot_b/1e6:.2f} M ({100*(tot_b-tot_a)/tot_a:+.3f}%)')
    d = sorted(((fb[k] - fa[k], k) for k in set(fa) | set(fb)), key=lambda t: t[0])
    for delta, k in d:
        if abs(delta) >= th: print(f'   {delta/1e6:+8.3f} M  {k}')
