# missites.py BINFILE BUILD CORPUS TOTAL_MISSES_K FUNC LINEFILE [N]: a function's mispredicted branches by source line: K a run, mean wait in cycles.
import sys,bisect,collections,subprocess,re
binf,b,c,tot,fn,lf=sys.argv[1:7]; N=int(sys.argv[7]) if len(sys.argv)>7 else 25
nm=[l.split() for l in open('out/iw/%s_%s.nm'%(b,c))]; nm=[x for x in nm if len(x)==3]; ad=[int(x[0],16) for x in nm]
m=collections.Counter(); w=collections.Counter(); F=collections.Counter(); n=0
for l in open('out/iw/%s_%s.miss'%(b,c)):
    a,x,r=l.split(); a=int(a,16); f=nm[bisect.bisect_right(ad,a)-1][2]; n+=1; F[f]+=1
    if f==fn: m[a]+=1; w[a]+=int(x)
k=float(tot)/n
u=sorted(m); q=subprocess.run(['/usr/lib/llvm-23/bin/llvm-symbolizer','--obj='+binf],input='\n'.join(hex(a) for a in u)+'\n',capture_output=True,text=True).stdout.strip('\n').split('\n\n')
import os
S=open(os.environ.get('SRC','/home/user/buster/src/buster/compiler/'+lf)).read().split('\n'); L=collections.defaultdict(lambda:[0,0,''])
for a,t in zip(u,q):
    x=t.split('\n'); y=None
    for i in range(0,len(x)-1,2):
        z=re.search(re.escape(lf)+r':(\d+)',x[i+1])
        if z and int(z.group(1)): y=int(z.group(1)); break
    e=L[y]; e[0]+=m[a]; e[1]+=w[a]; e[2]=x[0]
print('%s on %s: %.1f of %s K mispredicts, mean wait %.0f'%(fn,c,F[fn]*k,tot,sum(w.values())/max(1,sum(m.values()))))
for y,e in sorted(L.items(),key=lambda z:-z[1][0])[:N]: print('%6.1f K  wait %3.0f  %5s %-22s %s'%(e[0]*k,e[1]/e[0],y,e[2][:22],S[y-1].strip()[:115] if y else ''))
