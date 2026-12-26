# cgsum.py BASE DIR...: executed instructions, loads and stores of each program against BASE's
import sys,glob
P=['st','rad','link','lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables']
def get(d,p):
    for l in open('%s/cg.%s.1'%(d,p)):
        if l.startswith('summary:') or l.startswith('totals:'): return [int(x) for x in l.split()[1:4]]
base={p:get(sys.argv[1],p) for p in P}
print('%-34s'%'instructions, M'+' '.join('%14s'%p for p in P)+'  Lua'); print('%-34s'%sys.argv[1].split('/')[-1]+' '.join('%14.1f'%(base[p][0]/1e6) for p in P))
for d in sys.argv[2:]:
    x={p:get(d,p) for p in P}
    for i,n in ((0,''),(1,' loads'),(2,' stores')):
        lua=sum(x[p][i] for p in P[3:]),sum(base[p][i] for p in P[3:])
        print('%-34s'%(d.split('/')[-1]+n)+' '.join('%+13.2f%%'%(100*(x[p][i]-base[p][i])/base[p][0 if i==0 else i]) for p in P)+'  %+.2f%%'%(100*(lua[0]-lua[1])/lua[1]))
