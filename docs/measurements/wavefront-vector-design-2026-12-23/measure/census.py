import re,sys
from collections import Counter
fn=None; F={}
for l in open(sys.argv[1]):
    m=re.match(r'^([A-Za-z_][\w.$]*):',l)
    if m and not l.startswith('.L'): fn=m.group(1); F[fn]=dict(k=set(),z=set(),zs=0,zr=0,ks=0,kr=0,wide=False,n=0,low=False); continue
    if fn is None or not l.startswith('\t') or l.startswith('\t.'): continue
    d=F[fn]; d['n']+=1
    code=l.split('#')[0]
    d['k']|={int(x) for x in re.findall(r'%k([0-7])\b',code)}
    zz={int(x) for x in re.findall(r'%[zy]mm(\d+)',code)}
    d['z']|=zz; d['wide']|=bool(zz)
    c=re.search(r'# (\d+)-byte (Folded )?(Spill|Reload)',l)
    if c:
        b=int(c.group(1)); s=c.group(3)=='Spill'
        if 'kmov' in code: d['ks' if s else 'kr']+=1
        elif b in (32,64): d['zs' if s else 'zr']+=1
w=[d for d in F.values() if d['wide']]
mk=[d for d in F.values() if d['k']]
print('functions',len(F),'with ymm/zmm',len(w),'with masks',len(mk))
print('masks used by a function (k1-k7):',sorted(Counter(len(d['k']-{0}) for d in mk).items()))
print('functions that name all seven:',sum(1 for d in mk if len(d['k']-{0})==7),'; that name k0:',sum(1 for d in mk if 0 in d['k']))
print('functions that spill a mask to the stack:',sum(1 for d in F.values() if d['ks']),'spills',sum(d['ks'] for d in F.values()),'reloads',sum(d['kr'] for d in F.values()))
print('functions that spill ymm/zmm:',sum(1 for d in F.values() if d['zs']),'spills',sum(d['zs'] for d in F.values()),'reloads',sum(d['zr'] for d in F.values()))
print('wide registers named by a function: >16:',sum(1 for d in w if len(d['z'])>16),'all 32:',sum(1 for d in w if len(d['z'])==32),'of',len(w))
