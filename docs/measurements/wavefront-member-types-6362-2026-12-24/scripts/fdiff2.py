#!/usr/bin/env python3
# fdiff2.py BASE HEAD: functions whose code differs, with each address replaced by the symbol and offset that it lies in
import re,subprocess,sys,bisect
def load(b):
    t=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.split('\n'):
        p=l.split()
        if len(p)==3 and p[1] not in 'aUw': t.append((int(p[0],16),re.sub(r'\.(llvm\.)?\d+$','',p[2])))
    A=[x[0] for x in t]; N=[x[1] for x in t]
    def sym(a):
        i=bisect.bisect_right(A,a)-1
        return f'{N[i]}+{a-A[i]:x}' if i>=0 and A[0]<=a<A[-1]+0x100000 else hex(a)
    r={}; n=None
    for l in subprocess.run(['objdump','-d','--no-show-raw-insn',b],capture_output=True,text=True).stdout.split('\n'):
        m=re.match(r'^([0-9a-f]+) <(.+)>:$',l)
        if m: n=re.sub(r'\.(llvm\.)?\d+$','',m[2]); r[n]=[]; continue
        if n and '\t' in l:
            x=l.split('\t',1)[1]; x=re.sub(r'\s+',' ',x).strip()
            if re.match(r'(nop|data16|cs nop|xchg %ax,%ax)',x): continue
            x=re.sub(r'#.*?([0-9a-f]+) <[^>]*>',lambda m:'# '+sym(int(m[1],16)),x); x=re.sub(r'-?0x[0-9a-f]+\(%rip\)','(rip)',x)
            x=re.sub(r'\b([0-9a-f]{6}) <[^>]*>',lambda m:sym(int(m[1],16)),x); x=re.sub(r'(?<=[$ ,(-])0x([4-9a-f][0-9a-f]{5})\b',lambda m:sym(int(m[1],16)),x)
            r[n].append(x)
    return r
a,b=load(sys.argv[1]),load(sys.argv[2])
print('only in base:',sorted(set(a)-set(b)),'only in head:',sorted(set(b)-set(a)))
d=[n for n in a if n in b and a[n]!=b[n]]; print(len(d),'of',len(a),'differ'); 
for n in sorted(d,key=lambda n:-abs(len(b[n])-len(a[n])))[:40]:
    k=next((i for i,(x,y) in enumerate(zip(a[n],b[n])) if x!=y),None); print(' ',n,len(a[n]),len(b[n]),'|',a[n][k][:60] if k is not None else '','|',b[n][k][:60] if k is not None else '')
