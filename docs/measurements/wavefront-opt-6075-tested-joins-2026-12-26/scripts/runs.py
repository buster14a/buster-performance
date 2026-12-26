# runs.py FILE: failed runs, outputs, written files, and instructions against T
import sys,collections,statistics as st
D=collections.defaultdict(list); bad=0; F=collections.defaultdict(set); O=collections.defaultdict(set)
for l in open(sys.argv[1]):
    p=l.split()
    if p[0]=='#':
        if p[1]=='files': F[tuple(p[4:])].add(p[2])
        continue
    bad+=p[3]!='0'; D[(p[0],p[1])].append((int(p[4]),int(p[6]),int(p[7]))); O[p[0]].add(p[8])
print('runs',sum(map(len,D.values())),'failed',bad,'| files',[(k,sorted(v)) for k,v in F.items()],'| outputs',{k:len(v) for k,v in O.items()})
for q in (['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables'],['st'],['rad'],['link']):
    t=[sum(st.mean(x[1] for x in D[(p,a)]) for p in q) for a in 'TPQ']
    print('%-8s instructions P %+.2f%% Q %+.2f%%'%(q[0] if len(q)<2 else 'lua',100*(t[1]/t[0]-1),100*(t[2]/t[0]-1)))
