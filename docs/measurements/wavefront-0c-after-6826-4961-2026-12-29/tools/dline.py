#!/usr/bin/env python3
# dline.py BIN LAYOUTS ROW NTH...: the lines that L2 doesn't have, of single processes of ROW, by table and by function (mean of the files)
import sys,os,re,subprocess,collections,importlib.util,numpy as np,bisect
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
b,lay,row=sys.argv[1:4]; b=os.path.abspath(b); nth=[int(x) for x in sys.argv[4:]]; front=0x5200000; text=72<<10; K=int(os.environ.get('N','34'))
def fields(s):
    o=[]; on=False
    for l in open(lay):
        if re.search(r'\| struct %s$'%s,l): on=True; continue
        if on:
            if 'sizeof=' in l: break
            q=re.match(r'\s*(\d+) \|   (\S.*?)\s*$',l)
            if q: o.append((int(q.group(1)),q.group(2).split()[-1]))
    return o
S=fields('WfStaticFront'); low=next(a for a,n in S if n=='low'); eng=next(a for a,n in S if n=='eng')
R=[(0x400000,'image, constants'),(0x69fb40,'.data')]+[(front+a,n) for a,n in S if n not in('low','eng')]+[(front+low,"headers' text")]
F=fields('WfFrontMedium'); R+=[(front+low+text+a,n) for a,n in F]; R.append((front+low+text+1026176,"headers' text behind"))
E=fields('WfEngine'); big=[E[0]]
for (a,n),(c,_) in zip(E,E[1:]+[(E[-1][0]+4096,'')]):
    if c-a>=1024 or a-big[-1][0]>=4096: big.append((a,n))
R+=[(front+eng+a,'eng.'+n) for a,n in big]+[(0x15071000,'above .bss'),(0x7ff000000000,'stack of the kernel')]; R.sort(); A=[x[0] for x in R]; SA,SN=m.syms(b)
fl,un,cwd=m.args(row); T=collections.defaultdict(lambda:[0]*4); G=collections.defaultdict(lambda:[0]*4); H=[]
for n in nth:
    o='/dev/shm/uq/dl.out'; os.path.exists(o) and os.remove(o); subprocess.run([W+'/sde/kit/pinkit/pin','-t',W+'/pmu/obj-intel64/dline.so','-o',o,'--',b]+fl+[un[n]]+['-o','/dev/shm/uq/dl.o'],cwd=cwd or '/dev/shm/uq',capture_output=True,text=True)
    for l in open(o):
        if l[0]=='#': H.append([int(x) for x in re.findall(r' (\d+)',l)]); continue
        p=l.split(); ip=int(p[0],16); pg=int(p[1],16); v=[int(x) for x in p[2:]]
        t=T[R[bisect.bisect_right(A,pg+4095)-1][1]]; g=G[SN[bisect.bisect_right(SA,ip)-1]]
        for i in range(4): t[i]+=v[i]; g[i]+=v[i]
k=1/len(nth); h=[sum(x)*k for x in zip(*H)]
print('%s, %d files, a process: %.0f loads, %.0f stores, L1D misses %.0f; L1I misses %.0f, of them new %.0f, lost by L2 %.0f'%(row,len(nth),h[0],h[1],h[2],h[3],h[4],h[5]))
for t,D in(('table',T),('function',G)):
    print('  %-34s %8s %8s %8s %8s'%('by '+t,'new load','new store','lost ld','lost st')); s=[sum(v[i] for v in D.values())*k for i in range(4)]; print('  %-34s %8.0f %8.0f %8.0f %8.0f'%('all',*s))
    for n,v in sorted(D.items(),key=lambda x:-(x[1][0]+x[1][2]+.3*(x[1][1]+x[1][3])))[:K]: print('  %-34s %8.0f %8.0f %8.0f %8.0f'%(n,*[x*k for x in v]))
