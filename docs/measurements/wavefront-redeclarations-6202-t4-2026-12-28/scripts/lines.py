# lines.py EXE CNT FUNC GEXE: a function's counts by the line of the outermost inlined frame, and the innermost function there
import subprocess,sys,collections,re
exe,cnt,fn,g=sys.argv[1:5]
c={int(l.split()[0],16):int(l.split()[1]) for l in open(cnt).read().split('\n')[1:] if l}
def rng(e):
    for x in subprocess.run(['nm','-S',e],capture_output=True,text=True).stdout.split('\n'):
        f=x.split()
        if len(f)==4 and f[3].split('.')[0]==fn: return int(f[0],16),int(f[1],16)
a,n=rng(exe); b,m=rng(g); assert n==m,(n,m)
ad=[x for x in c if a<=x<a+n]
o=subprocess.run(['llvm-symbolizer','--obj='+g,'-i','-f','--output-style=JSON'],input='\n'.join(hex(x-a+b) for x in ad),capture_output=True,text=True).stdout
import json
t=collections.Counter()
for x,l in zip(ad,o.split('\n')):
    s=json.loads(l)['Symbol']; s=s if isinstance(s,list) else [s]
    top=s[-1]; t[(top['Line'],s[0]['FunctionName'] if len(s)>1 else '')]+=c[x]
for k,v in sorted(t.items()): print(k[0],k[1],v)
