#!/usr/bin/env python3
# coldorder.py COUNTED_BUILD ORDER_FILE: puts what the small processes use of the split build in front: functions and constants, then the cold parts that they do run
import os,collections,bisect,subprocess,sys
W=os.environ['WF_SCRATCH']; b=f'{W}/bin/{sys.argv[1]}/buster-cc'; S=[]
for l in subprocess.run(['nm','-n','--defined-only',b],capture_output=True,text=True).stdout.split('\n'):
    p=l.split()
    if len(p)==3: S.append((int(p[0],16),p[2]))
A=[a for a,_ in S]; size={S[i][1]:A[i+1]-A[i] for i in range(len(S)-1)}
use=collections.Counter(); ex=collections.Counter()
for c in ('1.musl1336','1.ctest220','1.lua33'):
    seen=set()
    for l in open(f'{W}/out/{sys.argv[1]}.{c}'):
        p=l.split(); a=int(p[0],16); n=S[bisect.bisect_right(A,a)-1][1]; seen.add(n); ex[n]+=int(p[4])
    for n in seen: use[n]+=1
o=[x for x in open(sys.argv[2]).read().split('\n') if x]
code={n for a,n in S if a>=0x480000}
small=[x for x in o if use.get(x,0)]; rest=[x for x in o if not use.get(x,0)]
cold=sorted((x for x in use if x.endswith('.cold')),key=lambda x:(-use[x],-ex[x])); extra=[x for x in use if not x.endswith('.cold') and x not in set(o)]
print(len(small),'functions used by small ones, %.0f KB of code'%(sum(size.get(x,0) for x in small if x in code)/1024),'then cold %.0f KB'%(sum(size[x] for x in cold)/1024),'not in the order file:',len(extra),'%.0f KB'%(sum(size[x] for x in extra)/1024))
open(sys.argv[2],'w').write('\n'.join(small+extra+cold+rest)+'\n')
