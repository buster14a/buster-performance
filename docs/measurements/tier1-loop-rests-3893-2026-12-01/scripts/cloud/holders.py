import sys
sys.path.insert(0, '/home/user/work/bin')
from dump import load, at
f = load(sys.argv[1])
pos = int(sys.argv[2])
for v, val in sorted(f['values'].items()):
    if val['info'].get('class') != '0': continue
    for (i, s, e, frags) in val['ivs']:
        if s <= pos < e:
            l = None
            for (p, x) in frags:
                if p <= pos: l = x
            if l and l.startswith('r') or len(sys.argv) > 3:
                print('v%d %s uses=%s I%d [%d,%d) %s frags=%s' % (v, val['info'].get('op'), val['info'].get('uses'), i, s, e, l, frags[:6]))
