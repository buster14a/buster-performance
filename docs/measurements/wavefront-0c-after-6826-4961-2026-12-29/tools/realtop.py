#!/usr/bin/env python3
# realtop.py ROW: 9700X share of user cycles by function (prof B3) beside the model's
import sys,re,importlib.util
sp=importlib.util.spec_from_file_location('spmu','tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
r=sys.argv[1]; N=int(sys.argv[2]) if len(sys.argv)>2 else 60
o='out/B.%s'%r if not r.endswith('_1') else 'out/B1.%s'%r[:-2]
f,t=m.load('bin/B/buster-cc',o); C=m.cost(t); U={}
for l in open('bp/prof/B3/%s.txt'%r):
    p=l.split()
    if p and p[0]=='U': U[p[2]]=float(p[1].rstrip('%'))
s=sum(U.values()); print('user share listed %.1f'%s)
R=[(v/s*100,100*m.cost(f[n])/C if n in f else 0,n) for n,v in U.items()]
for a,b,n in sorted(R,reverse=True)[:N]: print('%5.2f real %5.2f model %+5.2f %s'%(a,b,a-b,n))
print('most underrated'); 
for a,b,n in sorted(R,key=lambda x:x[1]-x[0])[:25]: print('%5.2f real %5.2f model %+5.2f %s'%(a,b,a-b,n))
