# toptab.py LOG: coldtop.sh's counts as main's values and the others' differences, in K a run.
import re,collections,sys
keys=['cycles','instructions','branch-misses','icmiss','icL2hit','icL2miss','ocmiss','slotFE','slotBE','ops','dfill']; base={}
print('%-7s %-4s'%('','')+' '.join('%11s'%k[:11] for k in keys))
for l in open(sys.argv[1]):
    p=l.split(None,2)
    if len(p)<3 or 'cycles' not in l: continue
    d={}
    for a,b in re.findall(r'(\S+) ([\d.]+)  ',p[2].replace('|','')+'  '): d.setdefault(a,float(b))
    v=[next((x for n,x in d.items() if n.startswith(k)),0) for k in keys]
    if p[0] not in base: base[p[0]]=v; print('%-7s %-4s'%(p[0],p[1])+' '.join('%11.0f'%x for x in v))
    else: print('%-7s %-4s'%(p[0],p[1])+' '.join('%+11.0f'%(x-z) for x,z in zip(v,base[p[0]])))
