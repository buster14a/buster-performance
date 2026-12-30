#!/usr/bin/env python3
# blocks.py BIN OUT FUNC: the function's disassembly with each block's executions and mispredicts
import sys,subprocess,re,importlib.util,bisect
sp=importlib.util.spec_from_file_location('spmu',__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
A,N=m.syms(sys.argv[1]); i=N.index(sys.argv[3]); a,b=A[i],A[i+1]
B={}
for l in open(sys.argv[2]):
    p=l.split(); x=int(p[0],16)
    if a<=x<b: B[x]=(int(p[1]),int(p[4]),int(p[5]))
T=sum(n*c for n,c,_ in B.values())
print('instructions',T)
d=subprocess.run(['llvm-objdump','-d','--no-show-raw-insn','--start-address=%d'%a,'--stop-address=%d'%b,sys.argv[1]],capture_output=True,text=True).stdout
for l in d.split('\n'):
    q=re.match(r'\s*([0-9a-f]+):\s*(.*)',l)
    if not q: continue
    x=int(q.group(1),16)
    if x in B: print('---- %d runs, %d ins = %.1f%%, %d misp'%(B[x][1],B[x][0],100*B[x][0]*B[x][1]/T,B[x][2]))
    print('%x  %s'%(x,q.group(2)[:110]))
