import re,collections
d={'base':collections.Counter(),'head':collections.Counter()}; runs=collections.Counter()
for l in open('/tmp/claude-0/s/624688678718/scratchpad/ab8/prof2.raw'):
    a,_,r=l.partition(' ')
    if '# Overhead' in r: runs[a]+=1
    m=re.match(r'\s*[\d.]+%\s+(\d+)\s+\[(.)\]\s+(\S+)',r)
    if m and m.group(2)!='k': d[a][m.group(3)]+=int(m.group(1))
b,h=d['base'],d['head']; n=runs['head'] or 1; k=190050/n/1e3
print(runs,'total M',round(sum(b.values())*k/1e3,1),round(sum(h.values())*k/1e3,1))
rows=sorted(set(b)|set(h),key=lambda s:-(h[s]-b[s])); c=0
for s in rows[:40]:
    c+=(h[s]-b[s])*k; print(f'{(h[s]-b[s])*k:7.0f}K sum {c:7.0f}K  main {b[s]*k:7.0f}K  {s}')
print('...')
for s in rows[-6:]: print(f'{(h[s]-b[s])*k:7.0f}K  main {b[s]*k:7.0f}K  {s}')
