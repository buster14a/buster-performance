# zl3.py FUNCTION [MIN K cycles] [FILE]: K cycles, K instructions and mispredicts a compile by source line of FUNCTION's own text; ALL for a list of functions
import sys,subprocess,collections
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'; b=S+'opt-g'; f=sys.argv[1]; mn=float(sys.argv[2]) if len(sys.argv)>2 else 15; F=sys.argv[3] if len(sys.argv)>3 else S+'bp/ad3.txt'
C=[]; E=[]
for l in open(F):
    q=l.split()
    if q[0]=='=':
        e,p=q[1].rsplit(':',1); E.append(e); C.append(collections.defaultdict(float)); k=float(p)/float(q[2])/(1e3)
    elif len(q)==2: C[-1][int(q[1],16)]+=int(q[0])*k
sy=sorted((int(l.split()[0],16),int(l.split()[1],16),l.split()[3]) for l in subprocess.run(['nm','-S','--defined-only',b],capture_output=True,text=True).stdout.splitlines() if len(l.split())==4)
if f=='ALL':
    import bisect
    A=[x[0] for x in sy]; T=collections.defaultdict(lambda:[0.0]*len(E))
    for i,c in enumerate(C):
        for a,n in c.items():
            j=bisect.bisect_right(A,a)-1
            if j>=0 and a<sy[j][0]+sy[j][1]: T[sy[j][2]][i]+=n
    print('%-40s'%'K a compile',' '.join('%14s'%e[-14:] for e in E)); print('%-40s'%'all',' '.join('%14.1f'%sum(t[i] for t in T.values()) for i in range(len(E))))
    for k,t in sorted(T.items(),key=lambda x:-x[1][0]):
        if 'b2_soa' in k and t[0]>=mn: print('%-40s'%k,' '.join('%14.1f'%x for x in t))
    sys.exit()
lo,n=[(x[0],x[1]) for x in sy if x[2]==f][0]; hi=lo+n
A=sorted(a for a in set().union(*C) if lo<=a<hi)
r=subprocess.run(['llvm-symbolizer-23','--obj='+b,'--output-style=GNU','--no-inlines','-f'],input='\n'.join(hex(a) for a in A)+'\n',capture_output=True,text=True).stdout.splitlines()
r=[x for x in r if x]; L=collections.defaultdict(lambda:[0.0]*len(E))
for a,x in zip(A,r[1::2]):
    q=tuple(x.split(' ')[0].rsplit(':',1))
    for i,c in enumerate(C): L[q][i]+=c.get(a,0)
print(f,' '.join('%s %.1f'%(e,sum(v[i] for v in L.values())) for i,e in enumerate(E)))
src={}
for (p,q),v in sorted(L.items(),key=lambda x:(x[0][0],int(x[0][1]) if x[0][1].isdigit() else 0)):
    if (mn>=0 and v[0]>=mn) or (len(v)>2 and v[2]>=abs(mn)):
        if p not in src:
            try: src[p]=open(p).read().split('\n')
            except: src[p]=[]
        t=src[p][int(q)-1].strip()[:120] if q.isdigit() and 0<int(q)<=len(src[p]) else ''
        print(' '.join('%6.1f'%x if i==2 else '%6.0f'%x for i,x in enumerate(v)),'%5s: %s'%(q,t))
