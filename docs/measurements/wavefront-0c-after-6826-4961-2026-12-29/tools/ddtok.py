#!/usr/bin/env python3
# ddtok.py FILE NEW BASE [REGEX]: the fewest tokens for which NEW and BASE say something else (or NEW's text matches REGEX and BASE's doesn't)
import sys,re,subprocess,os
F,NEW,BASE=sys.argv[1:4]; RX=sys.argv[4] if len(sys.argv)>4 else None; EX=os.environ.get('OPT','').split()
D='/dev/shm/ddtok.%d'%os.getpid(); os.makedirs(D,exist_ok=True); T=re.findall(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|#[^\n]*\n|[A-Za-z_]\w*|\d[\w.]*|->|\+\+|--|&&|\|\||[<>=!+\-*/%&|^]=|<<|>>|##|\.\.\.|\n|[^\s]',open(F).read())
def text(t): return ' '.join(t).replace(' \n ','\n')+'\n'
def out(b,p):
    r=subprocess.run([b]+EX+['-c',p,'-o',D+'/o.o'],capture_output=True,timeout=20); return r.returncode,re.sub(r'\S*t\.c:','t.c:',(r.stdout+r.stderr).decode(errors='replace')),open(D+'/o.o','rb').read() if r.returncode==0 else b''
def bad(t):
    open(D+'/t.c','w').write(text(t)); a=out(NEW,D+'/t.c'); b=out(BASE,D+'/t.c')
    return (re.search(RX,a[1]) is not None and re.search(RX,b[1]) is None) if RX else a!=b
assert bad(T),'the whole file does not differ'
n=2
while len(T)>1:
    k=max(1,len(T)//n); hit=False
    for i in range(0,len(T),k):
        c=T[:i]+T[i+k:]
        if c and bad(c): T=c; n=max(n-1,2); hit=True; break
    if not hit:
        if k==1: break
        n=min(n*2,len(T))
print(text(T)); open(D+'/t.c','w').write(text(T)); print('NEW ',out(NEW,D+'/t.c')[:2]); print('BASE',out(BASE,D+'/t.c')[:2])
