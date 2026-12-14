#!/usr/bin/env python3
# fndiff.py A.o B.o: the functions of two objects of one unit whose bytes differ (by symbol: size and code), and the
# sections whose sizes differ.
import subprocess, sys, re
def load(p):
    secs={}
    for l in subprocess.run(['readelf','-SW',p],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)',l)
        if m: secs[int(m.group(1))]=(m.group(2),int(m.group(5),16),int(m.group(6),16))
    data=open(p,'rb').read()
    syms={}
    for l in subprocess.run(['readelf','-sW',p],capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'\s*\d+:\s+([0-9a-f]+)\s+(\d+)\s+(FUNC|OBJECT)\s+(\S+)\s+(\S+)\s+(\d+)\s+(\S+)',l)
        if not m: continue
        value=int(m.group(1),16); size=int(m.group(2)); sec=int(m.group(6)); name=m.group(7)
        if sec not in secs: continue
        off=secs[sec][1]+value
        syms[(m.group(3),name)]=(size,data[off:off+size] if secs[sec][0]!='.bss' and secs[sec][0]!='.tbss' else b'',secs[sec][0],m.group(4),m.group(5))
    return secs,syms
sa,a=load(sys.argv[1]); sb,b=load(sys.argv[2])
for k in sorted(set(sa)|set(sb)):
    x=sa.get(k); y=sb.get(k)
    if x is None or y is None or x[0]!=y[0] or x[2]!=y[2]: print('section',k,x,y)
diff=[]
for k in sorted(set(a)|set(b)):
    x=a.get(k); y=b.get(k)
    if x is None or y is None: diff.append((k,'only in one',x and x[0],y and y[0])); continue
    if x[0]!=y[0]: diff.append((k,'size',x[0],y[0]))
    elif x[1]!=y[1]: diff.append((k,'bytes',sum(1 for i in range(len(x[1])) if x[1][i]!=y[1][i]),x[0]))
    elif x[3:]!=y[3:]: diff.append((k,'binding/visibility',x[3:],y[3:]))
print(len(a),'symbols;',len(diff),'differ')
for d in diff[:int(sys.argv[3]) if len(sys.argv)>3 else 40]: print(' ',d)
