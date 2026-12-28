#!/usr/bin/env python3
"""fill.py TEMPLATE OUT: the README with its numbers from confirm/."""
import sys, subprocess, statistics as S, os
here = os.path.dirname(os.path.abspath(__file__)); rec = os.path.join(here, '..', '..')
def med(c, m, a, k='wall_ms'):
    v = []
    for n in 'abc':
        head = None
        for l in open(f'{rec}/confirm/{n}.{c}.{m}.tsv'):
            r = l.rstrip('\n').split('\t')
            if head is None: head = r
            elif r[1] == a: v.append(float(r[head.index(k)]))
    return S.median(v)
w = lambda c, a, k='wall_ms': med(c, 'wall', a, k)
pct = lambda c: f'{(w(c, "4.candidate") / w(c, "3.processes") - 1) * 100:.0f}%'
rows = [('Stock Ninja 1.13.2 `-j8` with `buster-cc`', '1.ninja'), ('Ninja with a stub that copies ready objects', '2.stub'), ('Eight `buster-cc` processes with fixed shares', '3.processes'), ('**One process, eight engines, all rules**', '4.candidate'),
        ('The same, as first built', '4.unmapping')]
res = '| Milliseconds, median of 45 runs (Ninja 9) in three holds | musl, fresh tree | Lua, fresh tree |\n| --- | ---: | ---: |\n'
res += '\n'.join(f'| {t} | {"**" if a == "4.candidate" else ""}{w("musl", a):.1f}{"**" if a == "4.candidate" else ""} | {"**" if a == "4.candidate" else ""}{w("lua", a):.1f}{"**" if a == "4.candidate" else ""} |' for t, a in rows)
res += f'\n| One process: from its start to the last object | {w("musl", "4.candidate", "last_obj_ms"):.1f} | {w("lua", "4.candidate", "last_obj_ms"):.1f} |\n| One process: from its start to its end | {w("musl", "4.candidate", "done_ms"):.1f} | {w("lua", "4.candidate", "done_ms"):.1f} |'
s = open(sys.argv[1]).read()
for k, v in {'RESULT': res, 'FRESH_PCT': pct('musl'), 'LUA_PCT': pct('lua'), 'P8': f'{w("musl", "3.processes"):.1f}', 'NINJA_X': f'{w("musl", "1.ninja") / w("musl", "4.candidate"):.0f}', 'NINJA_LUA_X': f'{w("lua", "1.ninja") / w("lua", "4.candidate"):.1f}',
    'O_CAND': f'{w("musl", "o.candidate"):.1f}', 'O_P8': f'{w("musl", "o.processes"):.1f}', 'RULE': f'{w("musl", "4.candidate") - w("musl", "d.dirs"):.1f}', 'DEPS': f'{w("musl", "4.candidate") - w("musl", "d.nodeps"):.1f}', 'CHEAP': f'{w("musl", "d.cheap") - w("musl", "d.dirs"):.1f}',
    'TABLES': subprocess.run([sys.executable, f'{here}/tables.py', f'{rec}/confirm', 'a', 'b', 'c'], capture_output=True, text=True, check=True).stdout.strip()}.items(): s = s.replace(f'@{k}@', v)
assert '@' not in s.replace('@name', ''), [x for x in s.split() if '@' in x]
open(sys.argv[2], 'w').write(s)
