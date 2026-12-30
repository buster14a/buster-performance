#!/usr/bin/env python3
# ibsa.py LAYOUTS DIR ROW FRONT TEXT PERIOD [N]: which data the loads that miss L1 and L2 want: by table of a small process, and by function
import sys,re,numpy as np,collections,importlib.util,os
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
lay,d,r,front,text,per=sys.argv[1:7]; front=int(front,16); text=int(text); per=int(per); K=int(sys.argv[7]) if len(sys.argv)>7 else 30; B=os.environ.get('BIN',W+'/bin/vI1x/buster-cc')
def fields(s):
    o=[]; on=False
    for l in open(lay):
        if re.search(r'\| struct %s$'%s,l): on=True; continue
        if on:
            if 'sizeof=' in l: break
            q=re.match(r'\s*(\d+) \|   (\S.*?)\s*$',l)
            if q: o.append((int(q.group(1)),q.group(2).split()[-1]))
    return o
R=[(0x400000,'image'),(0x69fb40,'.data')]
S=fields('WfStaticFront'); low=next(a for a,n in S if n=='low'); eng=next(a for a,n in S if n=='eng')
for a,n in S:
    if n not in('low','eng'): R.append((front+a,n))
R.append((front+low,"headers' text")); R+= [(front+low+text+a,n) for a,n in fields('WfFrontMedium')]
E=[(a,n) for a,n in fields('WfEngine')]; big=[E[0]]
for (a,n),(b,_) in zip(E,E[1:]+[(E[-1][0]+4096,'')]):
    if b-a>=1024 or a-big[-1][0]>=8192: big.append((a,n))
R+=[(front+eng+a,'eng.'+n) for a,n in big]; R.append((0x15071000,'above .bss')); R.append((0x7ff000000000,'stack of the kernel')); R.sort(); A=np.array([x[0] for x in R],dtype=np.uint64)
T=np.dtype([('ip','<u4'),('tag','<u2'),('comp','<u2'),('la','<u8'),('d3','<u4'),('ml','<u2'),('tl','<u2'),('d2','<u4'),('pid','<u4')])
a=np.fromfile(f'{d}/{r.replace(":","_")}.bin',T); runs=sum(1 for _ in open(f'{d}/{r.replace(":","_")}.runs')); n=int(r.split(':')[1]) if ':' in r else 0
import json
a['ml']&=4095 # a bit that has nothing to do with the latency
units=len(open(f'{W}/args/{r.split(":")[0]}.units','rb').read().split(b"\0"))-1; procs=runs*((units+n-1)//n if n else 1)
ld=(a['d3']&1)==1; miss=((a['d3']>>7)&1)==1; l2=((a['d3']>>20)&1)==1; src=(a['d2']&7)|((a['d2']>>3)&24)
print('%s: %d runs, %d processes; sampled loads %d, stores %d; loads that miss L1 %d, L2 too %d'%(r,runs,procs,ld.sum(),(~ld).sum(),(ld&miss).sum(),(ld&miss&l2).sum()))
k=per/procs; x=a[ld&miss&l2]; y=a[ld&miss&~l2]; lat=x['ml'].astype(float)
print('  a process: %.0f loads, %.0f from L2 (mean %.0f cycles), %.0f from beyond (mean %.0f, median %.0f): latencies add up to %.0f K cycles'%(ld.sum()*k,len(y)*k,y['ml'].mean() if len(y) else 0,len(x)*k,lat.mean(),np.median(lat),lat.sum()*k/1e3))
print('  sources:',{int(s):round(float((src[ld&miss&l2]==s).sum()*k)) for s in np.unique(src[ld&miss&l2])})
def show(z,by,t):
    F=collections.Counter(); L=collections.Counter()
    for i,q in zip(by,z['ml']): F[i]+=1; L[i]+=int(q)
    tot=sum(L.values()); print('  by',t)
    for i,s in L.most_common(K): print('    %5.1f%% %6.0f loads %4.0f cycles each  %s'%(100*s/tot,F[i]*k,s/F[i],i))
show(x,[R[i][1] for i in np.searchsorted(A,x['la'],side='right')-1],'table')
SA,SN=m.syms(B); show(x,[SN[i] for i in np.searchsorted(np.array(SA,dtype=np.uint64),x['ip'].astype(np.uint64),side='right')-1],'function')
