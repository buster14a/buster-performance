# summary.py UNIT.WAY...: one line for each part: rows gone and their weighted share, at both bounds
import sys,re
for u in sys.argv[1:]:
    t=open(f'out/{u}.md').read()
    rows=re.search(r'\| rows \| (\d+) \| (\d+)',t); inner=re.search(r'in the unit\*\* \| (\d+)',t)[1]; once=re.search(r'with one call \| (\d+)',t)[1]
    fns=re.search(r'functions with code \| (\d+)',t)[1]
    print(f'{u}: rows {rows[1]}, functions {fns}, inner {inner}, with one call {once}, calls of inner {re.search(r"calls of an inner function . (\d+)",t)[1]}, indirect {re.search(r"through a pointer . (\d+)",t)[1]}')
    d={}
    for m in re.finditer(r'^\| ([^|]+) \| (shown|fixed point) \| (\d+) \(([\d.]+)%\) \| ([\d.]+)% \|.*?\| (\d+) \((\d+)\) \| (\d+) \(\d+\) \|$',t,re.M):
        d.setdefault(m[1],[]).append((m[3],m[4],m[5],m[6]))
    for k,v in d.items(): print(f'   {k:42} shown {v[0][0]:>6} {v[0][1]:>5}% w {v[0][2]}%   fixed {v[1][0]:>6} {v[1][1]:>5}% w {v[1][2]}%   direct {v[0][3]}/{v[1][3]}')
