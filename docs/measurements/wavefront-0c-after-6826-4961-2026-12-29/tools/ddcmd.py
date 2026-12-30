#!/usr/bin/env python3
# ddcmd.py FILE COMMAND: the fewest tokens of FILE for which `COMMAND file` still exits 0
import sys,re,subprocess,os
F,C=sys.argv[1:3]; D='/dev/shm/ddcmd.%d'%os.getpid(); os.makedirs(D,exist_ok=True)
T=re.findall(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|#[^\n]*\n|[A-Za-z_]\w*|\d[\w.]*|->|\+\+|--|&&|\|\||[<>=!+\-*/%&|^]=|<<|>>|##|\.\.\.|\n|[^\s]',open(F).read())
def text(t): return ' '.join(t).replace(' \n ','\n')+'\n'
def bad(t):
    open(D+'/t.c','w').write(text(t)); return subprocess.run([C,D+'/t.c'],capture_output=True).returncode==0
assert bad(T),'the whole file does not do it'
n=2
while len(T)>1:
    k=max(1,len(T)//n); done=False
    for i in range(0,len(T),k):
        t=T[:i]+T[i+k:]
        if t and bad(t): T=t; n=max(n-1,2); done=True; break
    if not done:
        if k==1: break
        n=min(n*2,len(T))
print(text(T))
