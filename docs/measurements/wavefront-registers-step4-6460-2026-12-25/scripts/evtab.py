# evtab.py FILE [MIN]: user cycles and branch misses by function, K a run, head minus base
import sys,collections
D=collections.defaultdict(lambda:[0,0,0,0])
for l in open(sys.argv[1]):
    a,e,f,v=l.split()[:4]; D[f][(2 if e.startswith('branch') else 0)+(a=='B')]+=float(v)
t=[sum(x[i] for x in D.values()) for i in range(4)]
print('%-44s %9s %9s %8s | %7s %7s'%('function, K cycles','base','head','diff','misses','diff')); print('%-44s %9.0f %9.0f %+8.0f | %7.1f %+7.1f'%('all',t[0],t[1],t[1]-t[0],t[2],t[3]-t[2]))
m=float(sys.argv[2]) if len(sys.argv)>2 else 100
for f,x in sorted(D.items(),key=lambda k:-abs(k[1][1]-k[1][0])):
    if abs(x[1]-x[0])>=m: print('%-44s %9.0f %9.0f %+8.0f | %7.1f %+7.1f'%(f[:44],x[0],x[1],x[1]-x[0],x[2],x[3]-x[2]))
