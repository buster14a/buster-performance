#!/usr/bin/env python3
# redl.py FILE CC OPT TEXT: drops lines, then tokens, while buster-wf-cc still says TEXT and buster-wf-opt -O2 accepts.
import sys,subprocess,re,os
f,cc,opt,txt=sys.argv[1:5]; d=f+'.red.c'
def ok(s):
    open(d,'w').write(s)
    a=subprocess.run([cc,'-w','-c',d,'-o','/dev/null'],capture_output=True,text=True,timeout=10)
    if a.returncode!=1 or txt not in a.stderr: return False
    return subprocess.run([opt,'-O2','-w','-c',d,'-o','/dev/null'],capture_output=True,text=True,timeout=10).returncode==0
def shrink(parts,join):
    n=max(1,len(parts)//2)
    while n>=1:
        i=0; hit=False
        while i<len(parts):
            t=parts[:i]+parts[i+n:]
            if ok(join(t)): parts=t; hit=True
            else: i+=n
        n=n if hit and n==1 else n//2
    return parts
s=open(f).read(); assert ok(s),'not interesting'
L=shrink(s.split('\n'),'\n'.join); s='\n'.join(L)
T=re.findall(r'"(?:\\.|[^"\\])*"|\w+|\s+|[^\w\s]',s); T=shrink(T,''.join); print(re.sub(r'\s*\n\s*','\n',''.join(T)).strip())
