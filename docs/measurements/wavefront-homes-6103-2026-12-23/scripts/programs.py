# tab.py DIR: the whole programs, cycles over main's build, by placement; clang -O2 and our own -O0 beside them
import glob,sys,statistics as st,collections as C
from math import exp,log
R=C.defaultdict(list)
for f in glob.glob(sys.argv[1]+'/*.txt'):
    for l in open(f):
        w=l.split()
        if l[0]!='#' and len(w)==11: R[w[0],w[1],w[2][0]].append([int(x) for x in w[5:10]])
P=['0','1040','2096','3168']; N={'st':'speedtest1','arithmetic':'Lua, arithmetic','calls':'Lua, calls','closures':'Lua, closures','strings':'Lua, strings','tables':'Lua, tables','rad':'`radbin`'}
print('| Program | Cycles, median | At each placement | Instructions | Mispredicts | clang `-O2` | Our `-O0` |\n| --- | ---: | --- | ---: | ---: | ---: | ---: |'); g=[]
for p in N:
    m=lambda a,i,n:st.median(v[i] for v in R[p,n,a])
    q=lambda a,i:st.median(m(a,i,n)/m('m',i,n) for n in P if R[p,n,a])
    r=[m('h',0,n)/m('m',0,n) for n in P]; g.append(st.median(r))
    print('| %s | **%.3f** | %s | %.3f | %.3f | %.2f | %.2f |'%(N[p],st.median(r),', '.join('%.3f'%x for x in r),q('h',1),q('h',2),q('c',0),q('o',0)))
print('| Geometric mean | **%.3f** | | | | | |'%exp(sum(map(log,g))/len(g)))
