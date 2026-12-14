#!/usr/bin/env python3
# flush.py DISPATCHED RETIRED MISPREDICTED [TOTALS]: the ops a compile dispatches and does not retire (the wrong paths'
# after mispredicted branches), by the part of the tape path, from three profiles by function (perf report --stdio
# --sort sym -n), each scaled to its event's whole-compile count (TOTALS: dispatched=..,retired=..,mispredicted=..).
import re, sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
names = ('dispatched', 'retired', 'mispredicted')
totals = dict((k, float(v)) for k, v in (kv.split('=') for kv in sys.argv[4].split(','))) if len(sys.argv) > 4 else {}
parts = {}; funcs = {}
for name, path in zip(names, sys.argv[1:4]):
    rows = {}
    for line in open(path):
        m = re.match(r'\s*([0-9.]+)%\s+(\d+)\s+\[(.)\]\s+(\S+)', line)
        if m: rows[m.group(4)] = rows.get(m.group(4), 0) + int(m.group(2))
    s = sum(rows.values())
    for f, v in rows.items():
        x = v / s * totals.get(name, s)
        parts.setdefault(part(f), dict.fromkeys(names, 0.0))[name] += x
        funcs.setdefault(f, dict.fromkeys(names, 0.0))[name] += x
def line(label, v):
    thrown = v['dispatched'] - v['retired']
    return '%-46s %10.2f %10.2f %10.2f %10.3f %10s' % (label, v['dispatched'] / 1e6, v['retired'] / 1e6, thrown / 1e6, v['mispredicted'] / 1e6, '%.0f' % (thrown / v['mispredicted']) if v['mispredicted'] > 2000 else '-')
print('%-46s %10s %10s %10s %10s %10s' % ('millions a compile', 'dispatched', 'retired', 'thrown', 'mispred.', 'thrown each'))
allv = {n: sum(p[n] for p in parts.values()) for n in names}
print(line('all', allv))
for g, pre in (('the generator', 'generator'), ('the front', 'front')):
    print(line(g, {n: sum(p[n] for k, p in parts.items() if k.startswith(pre)) for n in names}))
for k, p in sorted(parts.items(), key=lambda kv: -kv[1]['dispatched']): print(line(k, p))
print()
for f, v in sorted(funcs.items(), key=lambda kv: -kv[1]['dispatched'])[:24]: print(line(f[:45], v))
