import sys
sys.path.insert(0, '/home/user/work/bin')
from dump import load
f = load(sys.argv[1])
lo, hi, reg = int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
for v, val in sorted(f['values'].items()):
    if val['info'].get('class') != '0': continue
    for (i, s, e, frags) in val['ivs']:
        if e <= lo or s >= hi: continue
        for k, (p, x) in enumerate(frags):
            end = frags[k+1][0] if k + 1 < len(frags) else e
            if x == reg and p < hi and end > lo:
                print('v%d %s def=%s uses=%s allowed=%s I%d [%d,%d) frag %s [%d,%d)' % (v, val['info'].get('op'), val['info'].get('def'), val['info'].get('uses'), val['info'].get('allowed'), i, s, e, x, p, end))
