#!/bin/bash
# cnt.sh DRIVER...: how often the slots' prices are worked out, by corpus
S=/tmp/claude-0/s/038137940478/scratchpad/step4; cd $S; python3 -B - "$@" <<'P'
import sys,subprocess,re,collections,concurrent.futures as cf
from units import units
U=list(units())
def one(a):
    d,(c,cwd,fl,f)=a; r=subprocess.run([d,'-O2']+fl+['-c',f,'-o','/dev/null'],cwd=cwd,capture_output=True,text=True,errors='replace',env={'CNT':'1','PATH':'/usr/bin'})
    m=re.search(r'CNT (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)',r.stderr); return d.split('/')[-1],c,[int(x) for x in m.groups()] if m else None
T=collections.defaultdict(lambda:[0]*6)
with cf.ThreadPoolExecutor(4) as ex:
    for d,c,v in ex.map(one,[(d,u) for d in sys.argv[1:] for u in U]):
        if v: T[(c,d)]=[a+b for a,b in zip(T[(c,d)],v)]
print('%-8s %-10s %9s %12s %9s %10s %10s %11s'%('corpus','driver','priced','their ops','walks','questions','functions','with prices'))
for k in sorted(T): print('%-8s %-10s %9d %12d %9d %10d %10d %11d'%((k[0],k[1])+tuple(T[k])))
P
