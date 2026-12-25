#!/usr/bin/env python3
# fnsof.py BASE HEAD: the functions of src/buster/compiler/c_wavefront*.{c,h} whose text differs between two commits
import subprocess,sys,re
def files(c): return [l for l in subprocess.run(['git','ls-tree','-r','--name-only',c,'src/buster/compiler/'],capture_output=True,text=True).stdout.split() if 'c_wavefront' in l]
def fns(c,f):
    t=subprocess.run(['git','show',f'{c}:{f}'],capture_output=True,text=True).stdout.split('\n'); r={}; name=None; buf=[]; 
    for i,l in enumerate(t):
        if name is None:
            if l=='{' and i:
                k=i-1; h=[]
                while k>=0 and t[k].strip() and not t[k].startswith(('#','}','//')) and len(h)<14: h.insert(0,t[k]); k-=1
                m=re.search(r'(\w+)\((?!\()',re.sub(r'__attribute__\(\(.*?\)\)','',' '.join(h)))
                if m: name=m[1]; buf=h+[l]
        else:
            buf.append(l)
            if l=='}': r[name]='\n'.join(buf); name=None
    return r
a,b=sys.argv[1:3]; out=set()
for f in sorted(set(files(a))|set(files(b))):
    x,y=fns(a,f),fns(b,f)
    out|={n for n in set(x)|set(y) if x.get(n)!=y.get(n)}
print('\n'.join(sorted(out)))
